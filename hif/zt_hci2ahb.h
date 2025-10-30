/* SPDX-License-Identifier: GPL-2.0-or-later */
/**
 *
 *
 * hci2ahb
 *
 * Copyright (C) 2023-2023 Shandong ZTop Microelectronics Co., Ltd
 *
 */

#ifndef __ZT_HCI2AHB_H__
#define __ZT_HCI2AHB_H__

int zt_hci2ahb_switch(struct hif_node_st *hif_node, bool sw);
int zt_hci2ahb_read_reg(struct hif_node_st *hif_node, unsigned int addr, void* buf, int read_size);
int zt_hci2ahb_write_reg(struct hif_node_st *hif_node, unsigned int addr, void* data, int write_size);
int zt_wf_hw_read_reg(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size);
int zt_wf_hw_write_reg(struct hif_node_st *hif_node, unsigned int addr, void* data, int write_size);
int zt_bt_hw_read_reg(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size);
int zt_bt_hw_write_reg(struct hif_node_st *hif_node, unsigned int addr, void *data, int write_size);

#endif
