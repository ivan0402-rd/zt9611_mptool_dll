/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * device driver info
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT_DEVICE_H__
#define __ZT_DEVICE_H__

#define ZT_CHIP_PID_9611         0x9611
#define ZT_CHIP_PID_9612         0x9612

int zt_device_config(struct hif_node_st* hif_node);

#endif   /* __ZT_DEVICE_H__ */
