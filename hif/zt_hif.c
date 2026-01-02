#include <stdint.h>
#include <stdbool.h>
#include <Windows.h>
#include "ztop_mp.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_core_msg.h"
#include "zt_log.h"

void zt_hif_bulk_fw_init(struct hif_node_st *hif_node)
{
	ResetEvent(hif_node->h_event_fw);
	hif_node->fw_size = 0;
}

int zt_hif_bulk_fw_wait(struct hif_node_st *hif_node, int timeout)
{
	return !WaitForSingleObject(hif_node->h_event_fw, timeout);
}

void zt_hif_bulk_fw_post(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len)
{
	if (len <= HIF_BULK_MSG_BUF_SIZE) {
		memcpy(hif_node->fw_buffer, buff, len);
		hif_node->fw_size = len;
		SetEvent(hif_node->h_event_fw);
	}
}

void zt_hif_bulk_cmd_init(struct hif_node_st *hif_node)
{
	ResetEvent(hif_node->h_event_cmd);
	hif_node->cmd_size = 0;
}

int zt_hif_bulk_cmd_wait(struct hif_node_st *hif_node, int timeout)
{
	return !WaitForSingleObject(hif_node->h_event_cmd, timeout);
}

void zt_hif_bulk_cmd_post(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len)
{
	if (len <= HIF_BULK_MSG_BUF_SIZE) {
		memcpy(hif_node->cmd_rcv_buffer, buff, len);
		hif_node->cmd_size = len;
		SetEvent(hif_node->h_event_cmd);
	}
}

void zt_hif_msg_ack_init(struct hif_node_st *hif_node)
{
    hif_node->ack_compelte = 0;
}

int zt_hif_msg_ack_wait(struct hif_node_st *hif_node, int timeout_seconds)
{
    LARGE_INTEGER start, current, freq;
    QueryPerformanceFrequency(&freq);  // 获取计时器频率
    QueryPerformanceCounter(&start);   // 记录开始时间

    double interval = timeout_seconds * freq.QuadPart; // 计算目标计数值

    while (1) {
        QueryPerformanceCounter(&current); // 获取当前时间

        // 检查是否超时
        if ((current.QuadPart - start.QuadPart) >= interval) {
            return -1; // 超时返回0
        }

        // 检查目标变量是否为1
        if (hif_node->ack_compelte == 1) {
            ztop_log_dbg("===> wait cfm ok");
            return 0; // 检测到目标值返回1
        }

        // 短暂休眠减少CPU占用（1毫秒）
        Sleep(1);
    }

    return -1;
}

void zt_hif_msg_ack_post(struct hif_node_st *hif_node)
{
    hif_node->ack_compelte = 1;
}

#define MAX_USBCTRL_VENDORREQ_TIMES 3
#define USB_CONTROL_MSG_TIMEOUT     400
#define USB_REQUEST_TYPE_VENDOR_IN  0xC0
#define USB_REQUEST_TYPE_VENDOR_OUT 0x40
#define USB_REQUEST_SET_ADDRESS     5

int zt_hif_ctrl_write(struct hif_node_st *hif_node, unsigned int addr, void *data, int write_size)
{
    struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;
    int ret, retry_cnt = 0;
    unsigned char *ctrl_buff = malloc(write_size);
    if (!ctrl_buff) {
        fprintf(stderr, "Alloc ctrl_buf[size:%u] fail for USB write\n", write_size);
        return -1;
    }

    memcpy(ctrl_buff, data, write_size);

    while (retry_cnt < MAX_USBCTRL_VENDORREQ_TIMES) {
        ret = libusb_control_transfer(
            usb_mngt->libusb_device,
            USB_REQUEST_TYPE_VENDOR_OUT,
            USB_REQUEST_SET_ADDRESS,
            addr & 0xFFFF,  // wValue (16-bit)
            0,              // wIndex (interface)
            ctrl_buff,
            write_size,
            USB_CONTROL_MSG_TIMEOUT
        );

        if (ret == write_size) break;
        retry_cnt++;
    }

    free(ctrl_buff);

    if (retry_cnt == MAX_USBCTRL_VENDORREQ_TIMES) {
        fprintf(stderr, "Write reg[0x%x], size[%u] fail, status: %d\n", 
                addr, write_size, ret);
        return -1;
    }
    return 0;
}

int zt_hif_ctrl_read(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size)
{
    struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;
    int ret, retry_cnt = 0;
    unsigned char *ctrl_buff = malloc(read_size);
    if (!ctrl_buff) {
        fprintf(stderr, "Alloc ctrl_buf[size:%u] fail for USB read\n", read_size);
        return -1;
    }

    while (retry_cnt < MAX_USBCTRL_VENDORREQ_TIMES) {
        ret = libusb_control_transfer(
            usb_mngt->libusb_device,
            USB_REQUEST_TYPE_VENDOR_IN,
            USB_REQUEST_SET_ADDRESS,
            addr & 0xFFFF,  // wValue (16-bit)
            0,              // wIndex (interface)
            ctrl_buff,
            read_size,
            USB_CONTROL_MSG_TIMEOUT
        );

        if (ret == read_size) {
            memcpy(buf, ctrl_buff, read_size);
            break;
        }
        retry_cnt++;
    }

    free(ctrl_buff);

    if (retry_cnt == MAX_USBCTRL_VENDORREQ_TIMES) {
        fprintf(stderr, "Read reg[0x%x], size[%u] fail, status: %d\n", 
                addr, read_size, ret);
        return -1;
    }
    return 0;
}

int zt_hif_dev_init(struct hif_node_st *hif_node)
{
    uint8_t vif_idx;
	int ret;
   /**
	** Step1, download wifi firmware
	**/
	ret = hif_node->drv_ops->load_firmware(hif_node);
	if(ret < 0) {
		ztop_log_err("firmware download failed");
		return  -1;
	}

    if (hif_node->hif_dev.hif_type == HIF_UART &&
        hif_node->hif_dev.firmware_type == FIRMWARE_TYPE_BT_ONLY) {
        return 0;
    }
	/**
	** Step2, read firmware version and buffer info
	**/
	{
		struct version_info verison;

		ret = zt_msg_version_get(hif_node, &verison);
		if (ret) {
			ztop_log_err("Get firmware version failed");
			return -2;
		}
	}

	/*{
		struct buffer_info buffer_info;

		ret = zt_msg_buffer_info_get(hif_node, &buffer_info);
		if (ret) {
			ztop_log_err("Get firmware buffer info failed");
			return -2;
		}

		if (ZT_LIBUSB_RX_BUFFER_LEN < buffer_info.rx_buffer_size) {
			ztop_log_err("Get firmware buffer info failed");
			return -3;
		}
	}*/

	/**
	** Step3, ���mac������Monitorģʽ
	**/
	zt_msg_sys_reset(hif_node);
    /* start lmac fw */
    Sleep(100);
	zt_msg_sys_start(hif_node, 300);
    Sleep(100);
    zt_msg_sys_set_idle(hif_node, 0);

//	/**
//	** Step4, �������������Է�������
//	**/
//	{
//		struct vif_add_info vif_info;
//
//		vif_info.type = ZT_VIF_TYPE_STA;
//		vif_info.mac_addr[0] = 0x00;
//		vif_info.mac_addr[0] = 0x11;
//		vif_info.mac_addr[0] = 0x22;
//		vif_info.mac_addr[0] = 0x33;
//		vif_info.mac_addr[0] = 0x44;
//		vif_info.mac_addr[0] = 0x55;
//		vif_info.p2p = 0;
//		ret = zt_msg_if_add(hif_node, &vif_info, &vif_idx);
//		if (ret) {
//            ztop_log_err("Vif create failed");
//			return -EIO;
//		}
//
//		ztop_log_info("Create a vif, vif_idx=%d", vif_idx);
//	}
//
//	/**
//	** Step5, ��������
//	**/
//	{
//		uint8_t i;
//		uint8_t hw_queue;
//		struct edca_info edca_info;
//
//		edca_info.vif_idx = vif_idx;
//		edca_info.uapsd = 0;
//		edca_info.ac_param = 0xa42;
//
//		for ((hw_queue = 0); hw_queue < 4; hw_queue++) {
//            edca_info.hw_queue = hw_queue;
//			ret = zt_msg_edca_set(hif_node, &edca_info);
//			if (ret) {
//                ztop_log_err("Vif hw_queue=%d config failed", hw_queue);
//				return -EIO;
//			}
//		}
//	}
//
//	zt_msg_sys_set_idle(hif_node, 0);

	return 0;
}

int zt_hif_dev_exit(struct hif_node_st *hif_node)
{
    //zt_msg_sys_reset(hif_node);
    return 0;
}


