#include <stdint.h>
#include <stdbool.h>
#include <windows.h>

#include "zt_hif.h"
#include "hif_io.h"
#include "zt_os_mem.h"
#include "zt_log.h"
#include "zt9611_desc.h"

static DWORD hif_mutex_lock(HANDLE hMutex)
{
	return WaitForSingleObject(hMutex, INFINITE);
}

static BOOL hif_mutex_unlock(HANDLE hMutex)
{
	return ReleaseMutex(hMutex);
}

uint16_t zt_io_checksum(uint8_t *buff, int len, uint16_t init)
{
	uint16_t *ptr = (uint16_t *) buff;
	uint32_t loop;
	uint32_t i;
	uint16_t checksum = init;

	loop = len / sizeof(uint16_t);
	for (i = 0; i < loop; i++)
		checksum ^= (ptr[i]);

	return checksum;
}

int zt_hif_io_write_data(void *hif_info, uint8_t *buff, uint32_t buff_len, uint8_t addr,
						 int (*tx_callback_func)(void *param1, void *param2), void *param1, void *param2)
{
   struct hif_node_st *hif_node = hif_info;

   return hif_node->ops->hif_wf_data_write(hif_node, addr, (char *)buff, buff_len);
}

int zt_hif_io_write_data_async(void* hif_info, uint8_t* buff, uint32_t buff_len, uint8_t addr,
	int (*tx_callback_func)(void* param1, void* param2), void* param1, void* param2)
{
   struct hif_node_st* hif_node = hif_info;
   
   return hif_node->ops->hif_wf_async_write(hif_node, addr, (char*)buff, buff_len);
}

int zt_hif_boot_write(struct hif_node_st *hif_node, uint8_t send_cmd, uint8_t recv_cmd, uint8_t *send_buf, uint16_t send_len, uint8_t *recv_buf, uint16_t recv_len)
{
	uint16_t snd_pktLen = 0;
	uint16_t rcv_pktLen = 0;
	int ret = 0;
	uint8_t *buffer;
	uint8_t *send_buffer;
	struct protocol_base *protocol_base;

	ztop_log_dbg("[%s]:send_cmd-->0x%02x, recv_cmd-->0x%02x", __func__, send_cmd, recv_cmd);

	send_buffer = zt_kzalloc(512);
	if (send_buffer == NULL) {
		ztop_log_err("no memory for send boot read!");
		return -1;
	}

	hif_mutex_lock(&hif_node->cmd_mutex);
	protocol_base = (struct protocol_base *)send_buffer;
	protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
	protocol_base->len = cpu_to_le16(send_len + 1);
	protocol_base->reserved = 0;
	protocol_base->type = ZTOP_PKT_TYPE_FW;

	buffer = protocol_base->data;
	*buffer++ = send_cmd;
	if (send_len != 0)
		memcpy(buffer, send_buf, send_len);

	snd_pktLen = PROTOCOL_BASE_HEADER_SIZE + send_len + 1;

	zt_hif_bulk_fw_init(hif_node);

	if (zt_hif_io_write_data(hif_node, (uint8_t *)protocol_base, snd_pktLen, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
		ret = -1;
		goto hif_boot_write_exit;
	}

    zt_kfree(send_buffer);
	ZT_STATISTICS_INC(hif_node->send_totol_cnt);
	ZT_STATISTICS_INC(hif_node->send_cmd_cnt);

	if (recv_len == 0) {
		ret = 0;
		goto hif_boot_write_exit;
	}

	if (zt_hif_bulk_fw_wait(hif_node, HIF_BULK_MSG_TIMEOUT) == 0) {
		ztop_log_err("bulk access boot read timeout");
		ret = -1;
		goto hif_boot_write_exit;
	}

	rcv_pktLen = hif_node->fw_size;
	if (rcv_pktLen < (recv_len + 1)) {
		ztop_log_err("bulk access boot recv length error");
		ret = -1;
		goto hif_boot_write_exit;
	}

	buffer = hif_node->fw_buffer;
	if (buffer[0] != recv_cmd) {
		ztop_log_err("bulk access boot cmd error");
		ret = -1;
		goto hif_boot_write_exit;
	}
	buffer++;
	memcpy(recv_buf, buffer, recv_len);

hif_boot_write_exit:
	hif_mutex_unlock(&hif_node->cmd_mutex);
	return ret;
}

static uint16_t ztop_chksum_16(uint8_t *data, int half_word_cnt)
{
    uint16_t *us_ptr = (uint16_t *)data;
    int i;
    uint16_t checksum = 0;

    for (i = 0; i < half_word_cnt; i++)
        checksum ^= le16_to_cpu(*(us_ptr + i));
    return checksum;
}

static inline int __hif_cmd_write(struct hif_node_st *hif_node, uint8_t need_ack, uint16_t flag, uint16_t cmd, uint8_t *send_buf, uint32_t send_len, uint8_t *recv_buf, uint32_t recv_len)
{
    uint16_t snd_pktLen = 0;
    uint16_t rcv_pktLen = 0;
    uint16_t tmp_pktLen = 0;
    uint16_t head_len = 0;
    int ret = 0;
    struct zt9611_sideroad_txd *h_hd;
    struct protocol_base *protocol_base;
    struct protocol_cmd *protocol_cmd = NULL;

    //ztop_log_err("[%s]:cmd-->%d", __func__, cmd);

    hif_mutex_lock(&hif_node->cmd_mutex);
    if (hif_node->hif_dev.pid == 0x9612) {
        protocol_base = (struct protocol_base *)hif_node->cmd_snd_buffer;
        protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
        protocol_base->len = cpu_to_le16(PROTOCOL_CMD_HEADER_SIZE + send_len);
        protocol_base->reserved = 0;
        protocol_base->type = ZTOP_PKT_TYPE_CMD;

        head_len = PROTOCOL_BASE_HEADER_SIZE;
        protocol_cmd = (struct protocol_cmd *)(protocol_base + 1);
    } else if (hif_node->hif_dev.pid == 0x9611) {
        h_hd = (struct zt9611_sideroad_txd *)hif_node->cmd_snd_buffer;
        h_hd->data_type = ZTOP_OLD_PKT_TYPE_CMD;
        h_hd->hwseq_en = 1;
        h_hd->pkt_len = sizeof(struct protocol_cmd) + send_len; /* note: when send it, trans this data */
        h_hd->checksum = ztop_chksum_16((uint8_t *)h_hd, 9);

        head_len = sizeof(struct zt9611_sideroad_txd);
        protocol_cmd = (struct protocol_cmd *)(h_hd + 1);
    }

    if (!protocol_cmd) {
        ztop_log_err("protocol_cmd is NULL");
        return;
    }
    protocol_cmd->msg_id = cpu_to_le16(cmd);
    protocol_cmd->dest_id = cpu_to_le16(flag);
    protocol_cmd->src_id = cpu_to_le16(DRV_TASK_ID);
    protocol_cmd->param_len = cpu_to_le16(send_len);

    if (send_len != 0) {
        memcpy(protocol_cmd->param, send_buf, send_len);
    }

    snd_pktLen = head_len + PROTOCOL_CMD_HEADER_SIZE + send_len;

	zt_hif_bulk_cmd_init(hif_node);

    // print_hex_dump("send_DATA", hif_node->cmd_snd_buffer, snd_pktLen);
	if (need_ack == 1)
	{
		if (zt_hif_io_write_data_async(hif_node, (uint8_t*)hif_node->cmd_snd_buffer, snd_pktLen, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
			ztop_log_err("bulk access can't send data, cmd=0x%04X", cmd);
			ret = -1;
			goto hif_cmd_write_exit;
		}
	}
	else
	{
		if (zt_hif_io_write_data(hif_node, (uint8_t*)hif_node->cmd_snd_buffer, snd_pktLen, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
			ztop_log_err("bulk access can't send data, cmd=0x%04X", cmd);
			ret = -1;
			goto hif_cmd_write_exit;
		}
	}

	ZT_STATISTICS_INC(hif_node->send_totol_cnt);
	ZT_STATISTICS_INC(hif_node->send_cmd_cnt);

    zt_hif_msg_ack_init(hif_node);
    if (need_ack) {
        ztop_log_dbg("===> start ack wait...");
        if (zt_hif_bulk_cmd_wait(hif_node, HIF_BULK_MSG_TIMEOUT) == 0) {
            ztop_log_err("bulk access cmd read timeout, cmd=0x%04X", cmd);
            ret = -1;
            goto hif_cmd_write_exit;
        }

        zt_hif_bulk_cmd_init(hif_node);
        ztop_log_dbg("===> recv ack ,ignore it, wait cfm");
    }

    ztop_log_dbg("===> set ack complete...");
    zt_hif_msg_ack_post(hif_node);
    if (zt_hif_bulk_cmd_wait(hif_node, HIF_BULK_MSG_TIMEOUT) == 0) {
		ztop_log_err("bulk access cmd read timeout, cmd=0x%04X", cmd);
		ret = -1;
		goto hif_cmd_write_exit;
	}

	rcv_pktLen = hif_node->cmd_size;
	if (rcv_pktLen < PROTOCOL_CMD_HEADER_SIZE) {
		ztop_log_err("bulk access cmd recv length error, cmd=0x%04X, rcv_pktLen = %d", cmd, rcv_pktLen);
		ret = -1;
		goto hif_cmd_write_exit;
	}

	tmp_pktLen = rcv_pktLen - PROTOCOL_CMD_HEADER_SIZE;
	if (recv_len > tmp_pktLen)
		recv_len = tmp_pktLen;

	protocol_cmd = (struct protocol_cmd *)hif_node->cmd_rcv_buffer;
	if (le16_to_cpu(protocol_cmd->src_id) != flag) {
		ztop_log_err("bulk access flag error, only support mp or normal data, flag=%d, cmd=0x%04X", flag, cmd);
		ret = -1;
		goto hif_cmd_write_exit;
	}
	if (le16_to_cpu(protocol_cmd->msg_id) != (cmd + 1)) {
		ztop_log_err("bulk access cmd error, cmd=0x%04X", cmd);
		ret = -1;
		goto hif_cmd_write_exit;
	}

	if (recv_len > 0)
		memcpy(recv_buf, protocol_cmd->param, recv_len);

	hif_mutex_unlock(&hif_node->cmd_mutex);
	return recv_len;

hif_cmd_write_exit:
	hif_mutex_unlock(&hif_node->cmd_mutex);
	return ret;
}

int zt_hif_cmd_write_debug(struct hif_node_st *hif_node, uint8_t need_ack, uint16_t cmd, void *send_buf, uint32_t send_len, void *recv_buf, uint32_t recv_len)
{
	return __hif_cmd_write(hif_node, need_ack, 0x01, cmd, (uint8_t *)send_buf, send_len, (uint8_t *)recv_buf, recv_len);
}

int zt_hif_cmd_write_normal(struct hif_node_st *hif_node, uint8_t need_ack, uint16_t cmd, void *send_buf, uint32_t send_len, void *recv_buf, uint32_t recv_len)
{
	return __hif_cmd_write(hif_node, need_ack, 0x00, cmd, (uint8_t *)send_buf, send_len, (uint8_t *)recv_buf, recv_len);
}

int zt_hif_wait_fw_finish(struct hif_node_st *hif_node)
{
#define ZT_CORE_IND_MSG_FW_READY    512
	int ret = 0;
	struct protocol_cmd *protocol_cmd;

	hif_mutex_lock(&hif_node->cmd_mutex);
	if (zt_hif_bulk_fw_wait(hif_node, HIF_BULK_FW_FINISH_TIMEOUT) == 0) {
		ztop_log_err("bulk access cmd wait fw finish timeout");
		ret = -1;
		goto hif_fw_wait_exit;
	}

	protocol_cmd = (struct protocol_cmd *)hif_node->fw_buffer;
	if (le16_to_cpu(protocol_cmd->msg_id) != ZT_CORE_IND_MSG_FW_READY) {
		ztop_log_err("bulk access cmd wait fw finish msg_id error");
		ret = -1;
		goto hif_fw_wait_exit;
	}

hif_fw_wait_exit:
	hif_mutex_unlock(&hif_node->cmd_mutex);
	return ret;
}

#define IPC_E2A_MSG_HEAD_LEN  8 // FW send  msg_head + param
#define IPC_E2A_MSG_SIZE_BASE   256 // size in 4-byte words
#define IPC_E2A_MSG_PARAM_SIZE  IPC_E2A_MSG_SIZE_BASE

/// Message structure for MSGs from Emb to App
struct ipc_e2a_msg
{
    uint16_t id;                ///< Message id.
    uint16_t dummy_dest_id;
    uint16_t dummy_src_id;
    uint16_t param_len;         ///< Parameter embedded struct length.
    uint32_t param[IPC_E2A_MSG_PARAM_SIZE];  ///< Parameter embedded struct. Must be word-aligned.
    uint32_t pattern;           ///< Used to stamp a valid MSG buffer
};

void rwnx_rx_cmd_msg(struct hif_node_st *hif_node, uint8_t *buf, uint32_t len)
{
    struct zt9611_sideroad_rxd* rxd;
    enum ztop_sideroad_type sideroad_type;
    uint16_t sideroad_rxd_size;
    struct ipc_e2a_msg *msg;
    uint16_t target_msg_id, msg_id, src_id, dest_id, pld_len;

    if (len < sizeof(struct zt9611_sideroad_rxd)) {
        ztop_log_err("unexpected sideroad rxd len[%u]", len);
        return;
    }

    // print_hex_dump("get_response ", buf, len);

    rxd = (struct zt9611_sideroad_rxd*)buf;
    pld_len = rxd->pkt_len;
    sideroad_type = rxd->siderd_type;
    sideroad_rxd_size = ZT9611_SIDEROAD_RXD_LENGTH;

    msg = (struct ipc_e2a_msg *)(rxd + 1);

    if (sideroad_type == ZTOP_SIDERD_TYPE_E2A_MSG_TRIGGER) {
        /* fw resp id&dest_id, total 4B */
        if (pld_len < 4) {
            ztop_log_err("msg ack len[%u] err!", pld_len);
            return;
        }
        msg_id = msg_to_cpu_u16(msg->id);
        /* FW收到msg立刻回ack，回的内容是对于h2d方向的dest_id，故这里对于host是src_id */
        src_id = msg_to_cpu_u16(msg->dummy_dest_id);
        /* ack msgs from device */
        target_msg_id = msg_id;

        ztop_log_dbg(">>> rwnx_recv_ack id[%u]\n", msg_id);
    } else if (sideroad_type == ZTOP_SIDERD_TYPE_E2A_MSG_CONFIRM) {
        /* fw resp msg_hd & param(support 0B) at least 8B */
        if (pld_len < IPC_E2A_MSG_HEAD_LEN) {
            ztop_log_err("msg cfm len[%u] err!, at least [%u]B", pld_len, IPC_E2A_MSG_HEAD_LEN);
            return;
        }

        msg_id = msg_to_cpu_u16(msg->id);
        dest_id = msg_to_cpu_u16(msg->dummy_dest_id);
        src_id = msg_to_cpu_u16(msg->dummy_src_id);
        /* cfm msgs from device */
        target_msg_id = msg_id - 1;
        /* 过滤struct ipc_e2a_msg head */
        pld_len -= IPC_E2A_MSG_HEAD_LEN;

        ztop_log_dbg(">>> rwnx_recv_cfm id[%u]\n", msg_id);
    } else if (sideroad_type == ZTOP_SIDERD_TYPE_E2A_MSG_IND) {
        /* fw send msg_hd & param(support 0B) at least 8B */
        if (pld_len < IPC_E2A_MSG_HEAD_LEN) {
            ztop_log_err("msg cfm len[%u] err!, at least [%u]B\n", pld_len, IPC_E2A_MSG_HEAD_LEN);
            return;
        }

        msg_id = msg_to_cpu_u16(msg->id);
    } else if (sideroad_type == ZTOP_SIDERD_TYPE_E2A_DBG_LOG) {
        ztop_log_err("trace_log_send ignore it!\n");
        return;
    } else {
        ztop_log_err("unexpected sideroad type %d!\n", sideroad_type);
        return;
    }

    zt_hif_bulk_cmd_post(hif_node, buf + sideroad_rxd_size, len - sideroad_rxd_size);
}

int hif_cmd_recv_handler(struct hif_node_st *hif_node, uint8_t *buffer, uint32_t len)
{
	uint16_t msg_id;
	uint16_t src_id;
	struct protocol_cmd *protocol_cmd;

	if (len < PROTOCOL_CMD_HEADER_SIZE) {
		ztop_log_err("[%s]:recv too small cmd data", __func__);
		return -1;
	}

	protocol_cmd = (struct protocol_cmd *)buffer;
	if (le16_to_cpu(protocol_cmd->src_id) > 3) {
		ztop_log_err("[%s]:recv cmd unknown data", __func__);
		return 0;
	}

	src_id = le16_to_cpu(protocol_cmd->src_id);
	msg_id = le16_to_cpu(protocol_cmd->msg_id);
	if (src_id == 3)
		return 0; //ztop_virtual_tty_msg_handler(hif_node, msg_id, protocol_cmd->param, protocol_cmd->param_len);

	if ((msg_id >= 512) && (msg_id < 1024)) {
		ztop_log_warn("[%s]:recv cmd indication data", __func__);
		if (msg_id == 512)
			zt_hif_bulk_fw_post(hif_node, buffer, len);
		else
			ztop_log_warn("read unknown indication data, msg_id=%d", msg_id);
		return 0;
	}

	zt_hif_bulk_cmd_post(hif_node, buffer, len);

	return 0;
}

