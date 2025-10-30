/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * zt9612 tx handle
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT9612_TX_H__
#define __ZT9612_TX_H__

#pragma pack(1)
struct zt9612_tx_desc {
	uint32_t packet_addr;
	uint16_t mpdu_lengh;
	uint8_t  padding;
	uint8_t  packet_tid;
	uint8_t  vif_index;
	uint8_t  sta_id;
	uint8_t  hw_queue;
	uint8_t  frame_flag;
	uint16_t umac_flag;
	uint16_t mpdu_sn;
	uint16_t block_sn_win;
	uint16_t reserved_1;
	uint32_t mac_ctrl_info;
	uint32_t phy_ctrl_info;
};
#pragma pack()

#define ZT9612_TX_DESC_LENGTH       sizeof(struct zt9612_tx_desc)

extern int zt9612_fill_tx_desc(struct hif_node_st *hif_node, uint8_t *buffer, uint16_t mpdu_length);

#endif  /* __ZT9612_TX_H__ */
