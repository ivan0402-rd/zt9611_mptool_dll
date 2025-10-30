/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * zt9612 rx handle
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT9612_RX_H__
#define __ZT9612_RX_H__

#pragma pack(1)
struct zt9612_rx_desc {
	uint16_t mpdu_lengh;
	uint16_t ampdu_status;
	uint32_t tsf_low;
	uint32_t tsf_high;
	uint32_t rx_vector1_0;
	uint32_t rx_vector1_1;
	uint32_t rx_vector1_2;
	uint32_t rx_vector1_3;
	uint32_t rx_vector2_0;
	uint32_t rx_vector2_1;
	uint32_t mpdu_status;
	uint32_t phy_channel_info0;
	uint32_t phy_channle_info1;
};
#pragma pack()

#define ZT9612_RX_DESC_LENGTH       sizeof(struct zt9612_rx_desc)

extern int zt9612_parse_rx_desc(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len);

#endif  /* __ZT9612_RX_H__ */
