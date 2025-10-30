// SPDX-License-Identifier: GPL-2.0-only
/*
 * zt9612 tx handle
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#include "zt_hif.h"
#include "hif_io.h"
#include "zt9612_tx.h"
#include "zt_os_mem.h"
#include "zt_log.h"

#define ZTOP_EXPECTED_ACK_NO_ACK               0
#define ZTOP_EXPECTED_ACK_NORMAL_ACK           1
#define ZTOP_EXPECTED_ACK_BLOCK_ACK            2
#define ZTOP_EXPECTED_ACK_COMPRESSED_BLOCK_ACK 3

int zt9612_fill_tx_desc(struct hif_node_st *hif_node, uint8_t *buffer, uint16_t mpdu_length)
{
	struct protocol_base *protocol_base;
	struct zt9612_tx_desc *tx_desc;
	uint16_t pktlen = mpdu_length;
	int tx_desc_size = hif_node->drv_ops->tx_desc_size;
	uint32_t value32;

	protocol_base = (struct protocol_base *)(buffer);
	tx_desc = (struct zt9612_tx_desc *)protocol_base->data;
	memset(protocol_base, 0, tx_desc_size);

	/* filled the hif_hdr */
	protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
	protocol_base->len = cpu_to_le16(ZT9612_TX_DESC_LENGTH + pktlen);
	protocol_base->reserved = 0;
	protocol_base->type = ZTOP_PKT_TYPE_FRAME;

	/* filled the tx_desc */
	tx_desc->packet_addr = 0xFFFFFFFF;
	tx_desc->mpdu_lengh = cpu_to_le16(pktlen);
	tx_desc->packet_tid = 7;
	tx_desc->vif_index = 0;
	tx_desc->sta_id = 0xFF;
	tx_desc->umac_flag = 0;     /* no used in listv100 */
	tx_desc->mpdu_sn = cpu_to_le16(0x0000);
	tx_desc->block_sn_win = 0;	/* no used in listv100 */

	/* filled the mac_ctrl info */
	value32 = (((uint32_t)1) << 13);
	tx_desc->mac_ctrl_info = cpu_to_le32(value32);

	/* filled the phy_ctrl info */
	value32 = 0;
	value32 |= (((uint32_t)63) << 16);
	tx_desc->phy_ctrl_info = cpu_to_le32(value32);

	tx_desc->hw_queue  = MGT_QUEUE_INX;
	return tx_desc->hw_queue;
}
