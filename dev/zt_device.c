/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * device driver info
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */
 #include "zt_hif.h"
 #include "zt_os_mem.h"
 #include "zt_device.h"
 #include "zt_errorno.h"
 #include "zt_log.h"

extern const struct device_info_ops __zt9612_usb_device_info;
extern const struct device_info_ops __zt9612_uart_device_info;
extern const struct device_info_ops __zt9611_usb_device_info;

struct device_info_desc {
	 uint16_t vid;
	 uint16_t pid;
	 struct device_info_ops *device_ops;
};

struct device_info_desc __gdevice_info_all[] = {
    {0x350B, ZT_CHIP_PID_9611, &__zt9611_usb_device_info},
    {0x350B, ZT_CHIP_PID_9612, &__zt9612_usb_device_info},
    {0, 0, NULL}
};

static struct device_info_ops *zt_usb_device_info_find(uint16_t vid, uint16_t pid)
{
	int i;
	uint16_t device_num = ARRAY_SIZE(__gdevice_info_all);
	struct device_info_desc *device_desc;

	if (device_num <= 0) {
		return NULL;
	}

	for (i = 0; i < device_num; i++) {
		device_desc =  &__gdevice_info_all[i];

		if ((device_desc->vid == 0) || (device_desc->pid == 0)) {
			return NULL;
		}

		if ((device_desc->vid == vid) && (device_desc->pid == pid)) {
			return  device_desc->device_ops;
		}
	}

    ztop_log_err("device not find!");
    return NULL;
}

int zt_device_config(struct hif_node_st* hif_node)
{
    struct device_info_ops *drv_ops = NULL;
    if (!hif_node) {
        ztop_log_err("hif_node is NULL");
        return -ERR_INVAL;
    }

    ztop_log_info("device config with %d", hif_node->hif_dev.hif_type);

    if (hif_node->hif_dev.hif_type == HIF_USB) {
        hif_node->drv_ops = zt_usb_device_info_find(hif_node->hif_dev.vid, hif_node->hif_dev.pid);
        if (hif_node->drv_ops) {
            hif_node->ops = _zt_usb_node_ops_get();
        }
    } else if (hif_node->hif_dev.hif_type == HIF_UART) {
        hif_node->drv_ops = &__zt9612_uart_device_info;
        if (hif_node->drv_ops) {
            hif_node->ops = _zt_uart_node_ops_get();
        }
    }

    return 0;
}


