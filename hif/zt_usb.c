#include <stdint.h>
#include <stdbool.h>
#include <Windows.h>
#include "zt_hif.h"
#include "zt_usb.h"
#include "hif_io.h"
#include "zt_os_mem.h"
#include "zt_log.h"

//#ifdef _WIN64
//#pragma comment(lib, "libusb-1.0.a")
//#else
//#pragma comment(lib, "libusb-1.0.lib")
//#error "MP Dll can't support 32bit"
//#endif

static DWORD WINAPI libusb_handle_event_thread(LPVOID lParam)
{
    int ret;
	int handle_event = 1;
	struct hif_node_st *hif_node = (struct hif_node_st *)lParam;
	struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;
	struct libusb_context *ctx = usb_mngt->libusb_ctx;

	do {
		if ((ret = libusb_handle_events_completed(ctx, NULL)) < 0) {
			handle_event = 0;
		}
	} while (handle_event);

    ztop_log_info("libusb handle event thread exit");

	return 0;
}

static int libusb_interface_prase(struct hif_usb_mngt *usb_mngt, const struct libusb_interface *interface)
{
    int ret = 0;
    const struct libusb_interface_descriptor *interface_desc = interface->altsetting;


    ret = zt_btusb_intfs_parse(&usb_mngt->bt_intfs, interface_desc);
    if (ret < 0) {
        ztop_log_err("parse bt interface fail");
    }

    ret = zt_wfusb_intf_parse(&usb_mngt->wf_intfs, interface_desc);
    if (ret < 0) {
        ztop_log_err("parse wifi interface fail");
    }

    return 0;
}

static int __zt_usb_init(struct hif_node_st *hif_node)
{
    int i;
	int ret;
	DWORD  dwExitCode;
    struct libusb_device_descriptor desc;
    struct libusb_config_descriptor *config;
	libusb_device *usb_devcie;
	struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;

	/**
	** Step1, init libusb
	**/
    ret = libusb_init_context(/*ctx=*/&usb_mngt->libusb_ctx, /*options=*/NULL, /*num_options=*/0);
	if (ret < 0)  {
	   ztop_log_err("libusb init error");
       return -1;
	}

	/**
	** Step2, create event handler thread
	**/
	usb_mngt->event_thread = CreateThread(NULL,0, libusb_handle_event_thread, hif_node,0,0);

	/**
	** Step3, rx resource alloc
	**/
	/* wifi resource */
    ret = zt_wfusb_init(&usb_mngt->wf_intfs);
    if (ret < 0) {
        ztop_log_err("zt_wfusb init error");
        ret = -2;
        goto __usb_init_exit0;
    }
    /* bt resource */
    ret = zt_btusb_init(&usb_mngt->bt_intfs);
    if (ret < 0) {
        ztop_log_err("zt_wfusb init error");
        ret = -2;
        goto __usb_init_exit0;
    }

	/**
	** Step4, open the usb device
	**/
	usb_mngt->libusb_device = libusb_open_device_with_vid_pid(usb_mngt->libusb_ctx, hif_node->hif_dev.vid, hif_node->hif_dev.pid);
	if (usb_mngt->libusb_device == NULL) {
		ztop_log_err("libusb cann't open the device£¡");
        ret = -2;
		goto  __usb_init_exit0;
	}

    /**
	** Step5, prase the usb speed
	**/
	usb_devcie = libusb_get_device(usb_mngt->libusb_device);
	switch (libusb_get_device_speed(usb_devcie)) {
		case LIBUSB_SPEED_LOW:
			ztop_log_info("This a Low speed USB device");
			break;
		case LIBUSB_SPEED_FULL:
			ztop_log_info("This a Full speed USB device");
			break;
		case LIBUSB_SPEED_HIGH:
			ztop_log_info("This a High speed USB device");
			break;
		case LIBUSB_SPEED_SUPER:
			ztop_log_info("This a Super speed USB device");
			break;
		case LIBUSB_SPEED_SUPER_PLUS:
			ztop_log_info("This a Super_Plus speed USB device");
			break;
		default:
			ztop_log_info("This a Unknown speed USB device");
			break;
	}

    /**
	** Step6, get the usb device descriptor
	**/
	ret = libusb_get_device_descriptor(usb_devcie, &desc);
    if (ret < 0) {
		ztop_log_err("Get USB device discriptor failed");
		ret = -3;
		goto  __usb_init_exit1;
	}

	if (desc.bNumConfigurations != 1) {
		ztop_log_err("Current USB device is only support one config discriptor, but have %d", desc.bNumConfigurations);
		ret = -3;
		goto  __usb_init_exit1;
	}

    /**
	** Step7, prase the usb config descriptor
	**/
	ret = libusb_get_active_config_descriptor(usb_devcie, &config);
	if (LIBUSB_SUCCESS != ret) {
		ztop_log_err("Get USB Config discriptor failed");
		ret = -3;
		goto  __usb_init_exit1;
	}

	/**
	** Step8, get the useful interface  descriptor
	**/
    ztop_log_info("config->bNumInterfaces = %d\r\n", config->bNumInterfaces);
	for (i = 0; i < config->bNumInterfaces; i++)  {
		if(libusb_interface_prase(usb_mngt, &config->interface[i]) < 0) {
            ztop_log_err("Can't find useful interface discriptor");
            ret = -3;
            goto  __usb_init_exit1;
        }
	}

	libusb_free_config_descriptor(config);

    /**
	** Step9, config the usb device, set it can transfer by libusb
	**/
	//libusb_set_auto_detach_kernel_driver(usb_mngt->libusb_device, 1);
	//ret = libusb_kernel_driver_active(usb_mngt->h_libusb_device, usb_mngt->interface_number);
	
    ret = libusb_claim_interface(usb_mngt->libusb_device, usb_mngt->bt_intfs.bt_interface_number);
    if (LIBUSB_SUCCESS != ret) {
        ztop_log_err("Interface discriptor is not useful %d: %s\n",
              usb_mngt->bt_intfs.bt_interface_number, libusb_error_name(ret));
        ret = -3;
        goto  __usb_init_exit1;
    }
	ret = libusb_claim_interface(usb_mngt->libusb_device, usb_mngt->wf_intfs.wifi_interface_number);
	if (LIBUSB_SUCCESS != ret) {
        ztop_log_err("Interface discriptor is not useful %d: %s\n",
              usb_mngt->wf_intfs.wifi_interface_number, libusb_error_name(ret));
		ret = -3;
		goto  __usb_init_exit1;
	}

    if (hif_node->hif_dev.pid == 0x9611) {
        (void)zt9611_wf_power_on(hif_node);
        (void)zt9611_bt_power_on(hif_node);
    }

    /**
	** Step10, start usb in transfer, after this it can received usb packet
	**/
	libusb_clear_halt(usb_mngt->libusb_device, usb_mngt->wf_intfs.pipe_endp_in);

    libusb_clear_halt(usb_mngt->libusb_device, usb_mngt->bt_intfs.intr_ep->bEndpointAddress);
	zt_wfusb_read_request(hif_node);
	zt_btusb_read_request(hif_node);
	return 0;

__usb_init_exit2:
	libusb_release_interface(usb_mngt->libusb_device, usb_mngt->wf_intfs.wifi_interface_number);
__usb_init_exit1:
	libusb_close(usb_mngt->libusb_device);
__usb_init_exit0:
	// Cleanup resources
	GetExitCodeThread(usb_mngt->event_thread, &dwExitCode);
	TerminateThread(usb_mngt->event_thread, dwExitCode);
    libusb_exit(usb_mngt->libusb_ctx);

	// Free allocated memory for RX buffers
	zt_wfusb_deinit(&usb_mngt->wf_intfs);
    zt_btusb_deinit(&usb_mngt->bt_intfs);

	return ret;
}

static int __zt_usb_exit(struct hif_node_st *hif_node)
{
    int i;
	DWORD  dwExitCode;
	struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;

	zt_wfusb_read_stop(hif_node);
	zt_btusb_read_stop(hif_node);
	Sleep(500);
    zt_wfusb_deinit(&usb_mngt->wf_intfs);
    zt_btusb_deinit(&usb_mngt->bt_intfs);
    libusb_release_interface(usb_mngt->libusb_device, usb_mngt->bt_intfs.bt_interface_number);
	libusb_release_interface(usb_mngt->libusb_device, usb_mngt->wf_intfs.wifi_interface_number);
	//libusb_reset_device(usb_mngt->h_libusb_device);
	libusb_close(usb_mngt->libusb_device);
	GetExitCodeThread(usb_mngt->event_thread, &dwExitCode);
	TerminateThread(usb_mngt->event_thread, dwExitCode);
	libusb_exit(usb_mngt->libusb_ctx);
    return 0;
}

struct hif_node_ops zt_usb_node_ops = {
	.hif_wf_data_write          = zt_wfusb_write,
	.hif_init                   = __zt_usb_init,
	.hif_exit                   = __zt_usb_exit,
	.hif_wf_async_write 		= zt_wfusb_async_write,
};

struct hif_node_ops *_zt_usb_node_ops_get(void)
{
    return &zt_usb_node_ops;
}

