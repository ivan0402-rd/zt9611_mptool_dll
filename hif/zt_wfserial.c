#include "zt_errorno.h"
#include "zt_os_mem.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_log.h"
#include "ztop_mp.h"


int zt_wifi_serial_process(struct hif_node_st *hif_node, uint8_t *frame_buf, int actual_length)
{
    struct protocol_base *protocol_base;

    if (!hif_node || !frame_buf || !actual_length) {
        return -ERR_INVAL;
    }

    protocol_base = (struct protocol_base *)frame_buf;

    if (protocol_base->head != le32_to_cpu(ZT_PROTOCOL_HEAD_WLAN_MAGIC)) {
        ztop_log_warn("[%s]:recv wrong header data, error!!!", __func__);
    } else if (actual_length < (PROTOCOL_BASE_HEADER_SIZE + protocol_base->len)) {
        ztop_log_warn("[%s]:recv too small frame, len=%d", __func__, actual_length);
    } else {
        // Normal processing of protocol frames
        switch (protocol_base->type) {
            case ZTOP_PKT_TYPE_FRAME:
                ztop_log_info("ZT_PKT_TYPE_FRAME process");
                ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
                ZT_STATISTICS_INC(hif_node->recv_data_cnt);
                break;
            case ZTOP_PKT_TYPE_CMD:
                ztop_log_info("ZT_PKT_TYPE_CMD process");
                ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
                ZT_STATISTICS_INC(hif_node->recv_cmd_cnt);
                hif_cmd_recv_handler(hif_node, protocol_base->data, protocol_base->len);
                break;
            case ZTOP_PKT_TYPE_FW:
                ztop_log_info("ZT_PKT_TYPE_FW process");
                zt_hif_bulk_fw_post(hif_node, protocol_base->data, protocol_base->len);
                break;
            default:
                ztop_log_info("ZT_WF serial read unknown type packet");
                break;
        }
    }

    return 0;
}

// only serial use
int zt_wifi_open_fw_frame_pkt_send(struct hif_node_st *hif_node)
{
    uint8_t send_buf[1024] = {0};
    uint16_t snd_len = 0;
    struct protocol_base *protocol_base;
    struct protocol_cmd *protocol_cmd;

    protocol_base = (struct protocol_base *)send_buf;
    protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
    protocol_base->len = cpu_to_le16(PROTOCOL_CMD_HEADER_SIZE);
    protocol_base->reserved = 0;
    protocol_base->type = 0xFE;

    protocol_cmd = (struct protocol_cmd *)protocol_base->data;
    protocol_cmd->msg_id = cpu_to_le16(0xFFFF);
    protocol_cmd->dest_id = cpu_to_le16(0xFFFF);
    protocol_cmd->src_id = cpu_to_le16(DRV_TASK_ID);
    protocol_cmd->param_len = cpu_to_le16(0x0);

    snd_len = PROTOCOL_BASE_HEADER_SIZE + PROTOCOL_CMD_HEADER_SIZE;

    return hif_node->ops->hif_wf_data_write(hif_node, 0, (uint8_t *)protocol_base, snd_len);
}

ZT_DLL_EXPORT int zt_wifi_serial_open_fw_frame_send(void *handle)
{
    return zt_wifi_open_fw_frame_pkt_send((struct hif_node_st *)handle);
}

int zt_wifi_close_fw_frame_pkt_send(struct hif_node_st *hif_node)
{
    uint8_t send_buf[1024] = {0};
    uint16_t snd_len = 0;
    struct protocol_base *protocol_base;
    struct protocol_cmd *protocol_cmd;

    protocol_base = (struct protocol_base *)send_buf;
    protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
    protocol_base->len = cpu_to_le16(PROTOCOL_CMD_HEADER_SIZE);
    protocol_base->reserved = 0;
    protocol_base->type = 0xFF;

    protocol_cmd = (struct protocol_cmd *)protocol_base->data;
    protocol_cmd->msg_id = cpu_to_le16(0xFFFF);
    protocol_cmd->dest_id = cpu_to_le16(0xFFFF);
    protocol_cmd->src_id = cpu_to_le16(DRV_TASK_ID);
    protocol_cmd->param_len = cpu_to_le16(0x0);

    snd_len = PROTOCOL_BASE_HEADER_SIZE + PROTOCOL_CMD_HEADER_SIZE;

    return hif_node->ops->hif_wf_data_write(hif_node, 0, (uint8_t *)protocol_base, snd_len);
}

ZT_DLL_EXPORT int zt_wifi_serial_close_fw_frame_send(void *handle)
{
    return zt_wifi_close_fw_frame_pkt_send((struct hif_node_st *)handle);
}


