/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * bt bsae option
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT_BT_BASE_OPS_H__
#define __ZT_BT_BASE_OPS_H__

int zt_bt_send_hci_cmd_with_event(struct hif_node_st* hif_node,
    uint16_t op_code, uint8_t* payload, uint8_t payload_len,
    uint8_t event_type, uint8_t* event, uint32_t* event_len);


#endif
