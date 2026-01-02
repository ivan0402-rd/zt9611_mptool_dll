/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * hif io handler
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __HIF_IO_H__
#define __HIF_IO_H__

/* string: WLAN */
#define ZT_PROTOCOL_HEAD_WLAN_MAGIC      0x4E414C57

#pragma pack(1)
struct protocol_base {
	uint32_t head;
	uint16_t len;
	uint8_t  reserved;
	uint8_t  type;
	uint8_t  data[];
};

struct protocol_cmd {
	uint16_t msg_id;
	uint16_t dest_id;
	uint16_t src_id;
	uint16_t param_len;
	uint8_t  param[];
};
#pragma pack()

#define PROTOCOL_BASE_HEADER_SIZE   sizeof(struct protocol_base)
#define PROTOCOL_CMD_HEADER_SIZE    sizeof(struct protocol_cmd)
#define DRV_TASK_ID 100


uint16_t zt_io_checksum(uint8_t *buff, int len, uint16_t init);
int zt_hif_io_write_data(void *hif_info, uint8_t *buff, uint32_t buff_len, uint8_t addr,
						 int (*tx_callback_func)(void *param1, void *param2), void *param1, void *param2);
int zt_hif_boot_write(struct hif_node_st *hif_node, uint8_t send_cmd, uint8_t recv_cmd, uint8_t *send_buf, uint16_t send_len, uint8_t *recv_buf, uint16_t recv_len);
int zt_hif_cmd_write_debug(struct hif_node_st *hif_node, uint8_t need_ack, uint16_t cmd, void *send_buf, uint32_t send_len, void *recv_buf, uint32_t recv_len);
int zt_hif_cmd_write_normal(struct hif_node_st *hif_node, uint8_t need_ack, uint16_t cmd, void *send_buf, uint32_t send_len, void *recv_buf, uint32_t recv_len);
int zt_hif_wait_fw_finish(struct hif_node_st *hif_node);
void rwnx_rx_cmd_msg(struct hif_node_st *hif_node, uint8_t *buf, uint32_t len);
int hif_cmd_recv_handler(struct hif_node_st *hif_node, uint8_t *buffer, uint32_t len);
int zt_hif_io_write_data_async(void* hif_info, uint8_t* buff, uint32_t buff_len, uint8_t addr,
							   int (*tx_callback_func)(void* param1, void* param2), void* param1, void* param2);
#endif // __HIF_IO_H__
