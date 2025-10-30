// SPDX-License-Identifier: GPL-2.0-only
/*
 * zt9612 rx handle
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#include "zt_hif.h"
#include "zt9612_rx.h"
#include "zt_types.h"
#include "hif_io.h"
#include "zt_log.h"
#include "zt_os_mem.h"

#define ZTOP_RX_HD_DECR_UNENC           0
#define ZTOP_RX_HD_DECR_WEP             1
#define ZTOP_RX_HD_DECR_TKIP            2
#define ZTOP_RX_HD_DECR_CCMP128         3
#define ZTOP_RX_HD_DECR_CCMP256         4
#define ZTOP_RX_HD_DECR_GCMP128         5
#define ZTOP_RX_HD_DECR_GCMP256         6
#define ZTOP_RX_HD_DECR_WAPI            7
#define ZTOP_RX_DECR_STATUS_GET(a)		((a >> 2) & 0x0F)

#define ZTOP_FORMATMOD_NON_HT           0
#define ZTOP_FORMATMOD_NON_HT_DUP_OFDM  1
#define ZTOP_FORMATMOD_HT_MF            2
#define ZTOP_FORMATMOD_HT_GF            3
#define ZTOP_FORMATMOD_VHT              4
#define ZTOP_FORMATMOD_HE_SU            5
#define ZTOP_FORMATMOD_HE_MU            6
#define ZTOP_FORMATMOD_GET(a)           ((a) & 0x0F)

int zt9612_parse_rx_desc(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len)
{
	uint8_t  padding_len;
	uint8_t  value8;
	int8_t   rssi;
	uint16_t value16;
	uint32_t value32;
	int nb_chains, signal;
	int hdr_len, pkt_len, tot_len;
	struct zt9612_rx_desc *rx_desc;
	struct protocol_base *protocol_base;

	padding_len = buff[6];
	//ztop_log_info("[%s]: rx padding size of %d", __func__, padding_len);
	protocol_base = (struct protocol_base *)buff;
	hdr_len = PROTOCOL_BASE_HEADER_SIZE + ZT9612_RX_DESC_LENGTH + padding_len;
	tot_len = le16_to_cpu(protocol_base->len) + PROTOCOL_BASE_HEADER_SIZE;
	rx_desc = (struct zt9612_rx_desc *)&protocol_base->data[padding_len];
	pkt_len = le16_to_cpu(rx_desc->mpdu_lengh);

	value32 = le32_to_cpu(rx_desc->mpdu_status);
	if ((!(value32 & ZT_BIT(13)))) {
		ztop_log_err("[%s]: recv a error packet, mpdu_status=0x%08x", __func__, value32);

		ZT_STATISTICS_INC(hif_node->recv_drop_cnt);
		return tot_len;
	}

	return tot_len;
}
