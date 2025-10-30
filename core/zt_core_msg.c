// SPDX-License-Identifier: GPL-2.0-only
/*
 * driver and the firmware communication
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#include "ztop_mp.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_os_mem.h"
#include "zt_core_msg.h"
#include "zt_log.h"

void zt_msg_error_handler(uint8_t result)
{
	switch (result) {
	case 1:
		ztop_log_warn("msg param error");
		break;
	default:
		ztop_log_warn("msg unknown error, result=%d", result);
		break;
	}
}

int zt_msg_sys_reset(struct hif_node_st *hif_node)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_RESET, NULL, 0, NULL, 0);
}

int zt_msg_sys_start(struct hif_node_st *hif_node, uint32_t uapsd_timeout)
{
    uint8_t need_ack = 0;
    struct start_req req;
    int ret;

    memset(&req, 0, sizeof(struct start_req));

    if (hif_node->hif_dev.pid == 0x9612) {
        ret = zt_ini_custom_zt9612_priv(&req.ini_file);
        if (ret) {
            ztop_log_warn("get ini file fail = %d", ret);
        }
    } else if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    req.uapsd_timeout = cpu_to_le32(uapsd_timeout);
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_START, &req, sizeof(req), NULL, 0);
}

int zt_msg_sys_set_idle(struct hif_node_st *hif_node, uint8_t hw_idle)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_IDLE_SET, &hw_idle, 1, NULL, 0);
}

int zt_msg_version_get(struct hif_node_st *hif_node, struct version_info *version)
{
    uint8_t need_ack = 0;
    struct mm_version_cfm cfm;
    int ret;
    uint8_t *recv_buf = (uint8_t *)version;
    uint8_t recv_len = sizeof(struct version_info);

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
        recv_buf = &cfm;
        recv_len = sizeof(struct mm_version_cfm);
    }

    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_VERSION, NULL, 0, recv_buf, recv_len);
    if (ret != recv_len) {
        return -1;
    }

    if (hif_node->hif_dev.pid == 0x9611) {
        version->lmac_version = cfm.version_lmac;
        version->mac_hw_version1 = cfm.version_machw_1;
        version->mac_hw_version2 = cfm.version_machw_2;
        version->phy_version1 = cfm.version_phy_1;
        version->phy_version2 = cfm.version_phy_2;
    }

    ztop_log_info("LMAC Version:%d.%d.%d.%d", (version->lmac_version >> 24)&0xFF, (version->lmac_version >> 16)&0xFF,
                                              (version->lmac_version >> 8)&0xFF, version->lmac_version & 0xFF);
    ztop_log_info("MAC Version 1:0x%x", version->mac_hw_version1);
    ztop_log_info("MAC Version 2:0x%x", version->mac_hw_version2);
    ztop_log_info("PHY Version 1:0x%x", version->phy_version1);
    ztop_log_info("PHY Version 2:0x%x", version->phy_version2);

    return 0;
}

int zt_msg_buffer_info_get(struct hif_node_st *hif_node, struct buffer_info *buffer_info)
{
    uint8_t need_ack = 0;
	int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
	ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BUFFER_INFO_GET, NULL, 0, buffer_info, sizeof(struct buffer_info));
	if (ret != sizeof(struct buffer_info))
		return -1;

	return 0;
}

int zt_msg_efuse_mac_addr_get(struct hif_node_st *hif_node, uint8_t *mac_addr)
{
    uint8_t need_ack = 0;
	uint8_t sub_cmd = 0;
	uint8_t result;
	uint8_t recv_buffer[7];
	int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_EFUSE_READ, &sub_cmd, 1, recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
		return -1;

	result = recv_buffer[0];
	if (result != 0x00) {
		zt_msg_error_handler(result);
		return -result;
	}

	memcpy(mac_addr, &recv_buffer[1], 6);
	return 0;
}

int zt_msg_if_add(struct hif_node_st *hif_node, struct vif_add_info *vif_info, uint8_t *vif_idx)
{
    uint8_t need_ack = 0;
	uint8_t recv_buffer[2];
	uint8_t result;
	int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
	ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_IF_ADD, vif_info, sizeof(struct vif_add_info), recv_buffer, sizeof(recv_buffer));
	if (ret != sizeof(recv_buffer))
		return -1;

	result = recv_buffer[1];
	if (result != 0x00) {
		zt_msg_error_handler(result);
		return -result;
	}

	*vif_idx = recv_buffer[0];
	return 0;
}

int zt_msg_if_remove(struct hif_node_st *hif_node, uint8_t vif_idx)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
	return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_IF_REMOVE, &vif_idx, 1, NULL, 0);
}

int zt_msg_sta_add(struct hif_node_st *hif_node, struct sta_add_info *sta_add_info, struct sta_add_ans *sta_add_ans)
{
    uint8_t need_ack = 0;
	uint8_t recv_buffer[3];
	uint8_t result;
	int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
	ret = zt_hif_cmd_write_normal(hif_node, need_ack,  ZT_CORE_MSG_CMD_STA_ADD, sta_add_info, sizeof(struct sta_add_info), recv_buffer, sizeof(recv_buffer));
	if (ret != sizeof(recv_buffer))
		return -1;

	result = recv_buffer[2];
	if (result != 0x00) {
		zt_msg_error_handler(result);
		return -result;
	}

	sta_add_ans->sta_idx = recv_buffer[0];
	sta_add_ans->hw_sta_idx = recv_buffer[1];
	return 0;
}

int zt_msg_sta_del(struct hif_node_st *hif_node, uint8_t sta_idx)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_STA_DEL, &sta_idx, 1, NULL, 0);
}

int zt_msg_edca_set(struct hif_node_st *hif_node, struct edca_info *edca_info)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_EDCA_SET, edca_info, sizeof(struct edca_info), NULL, 0);
}

int zt_msg_channel_set(struct hif_node_st *hif_node, struct channel_info *channel_info, struct channel_info_ans *info_ans)
{
    uint8_t need_ack = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_CHANNEL_SET, channel_info, sizeof(struct channel_info), info_ans, sizeof(struct channel_info_ans));
    if (ret != sizeof(struct channel_info_ans))
        return -1;

    return 0;
}

int zt_msg_scan_ctrl(struct hif_node_st *hif_node, uint8_t mode)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_SCAN, &mode, 1, NULL, 0);
}

int zt_msg_dtim_set(struct hif_node_st *hif_node, uint8_t dtim_period)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_DTIM_SET, &dtim_period, sizeof(dtim_period), NULL, 0);
}

int zt_msg_beacon_int_set(struct hif_node_st *hif_node, uint8_t vif_index,  uint16_t beacon_int)
{
    uint8_t send_buffer[3];
    uint8_t need_ack = 0;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    send_buffer[0] = vif_index;
    send_buffer[1] = beacon_int & 0xFF;
    send_buffer[2] = (beacon_int >> 8) & 0xFF;

    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BEACON_INT_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_vif_state_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t active, uint16_t aid)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[4];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    send_buffer[0] = vif_index;
    send_buffer[1] = active;
    send_buffer[2] = aid & 0xFF;
    send_buffer[3] = (aid >> 8) & 0xFF;

    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_VIF_STATE_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_bssid_set(struct hif_node_st *hif_node, uint8_t vif_index, const uint8_t *bssid)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[7];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = vif_index;
    memcpy(&send_buffer[1], bssid, 6);

    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BSSID_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_basic_rate_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t band, uint32_t rates)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[6];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = vif_index;
    send_buffer[1] = band;
    send_buffer[2] = rates & 0xFF;
    send_buffer[3] = (rates >> 8) & 0xFF;
    send_buffer[4] = (rates >> 16) & 0xFF;
    send_buffer[5] = (rates >> 24) & 0xFF;

    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BASIC_RATE_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_slottime_set(struct hif_node_st *hif_node, int use_short_slot)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[1];

    send_buffer[0] = use_short_slot ? 9 : 20;
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_SLOTTIME_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_key_add(struct hif_node_st *hif_node, struct key_info *key_info, uint8_t *hw_key_idx)
{
    uint8_t need_ack = 0;
    uint8_t recv_buffer[2];
    uint8_t result;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_KEY_ADD, key_info, sizeof(struct key_info), recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    *hw_key_idx = recv_buffer[1];
    return 0;
}

int zt_msg_key_del(struct hif_node_st *hif_node, uint8_t hw_key_idx)
{
    uint8_t need_ack = 0;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_kEY_DEL, &hw_key_idx, sizeof(hw_key_idx), NULL, 0);
}

int zt_msg_ba_add(struct hif_node_st *hif_node, struct ba_info *ba_info)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BA_ADD, ba_info, sizeof(struct ba_info), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_msg_ba_del(struct hif_node_st *hif_node, uint8_t sta_idx, uint8_t tid)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[3];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = sta_idx;
    send_buffer[1] = 0;
    send_buffer[2] = tid;
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BA_DEL, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_msg_power_set(struct hif_node_st *hif_node, uint8_t vif_index, int8_t power, struct power_info_ans *info_ans)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[2];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    send_buffer[0] = vif_index;
    send_buffer[1] = power;
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_POWER_SET, send_buffer, sizeof(send_buffer), info_ans, sizeof(struct power_info_ans));
    if (ret != sizeof(struct power_info_ans))
        return -1;

    return 0;
}

int zt_msg_ps_mode_set(struct hif_node_st *hif_node, uint8_t ps_mode)
{
    uint8_t need_ack = 0;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_PS_MODE_SET, &ps_mode, sizeof(ps_mode), NULL, 0);
}


int zt_msg_ps_options_set(struct hif_node_st *hif_node, uint8_t vif_index, uint16_t listen_interval, uint8_t listen_bc_mc)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[4];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = vif_index;
    send_buffer[1] = listen_interval & 0xFF;
    send_buffer[2] = (listen_interval >> 8) & 0xFF;
    send_buffer[3] = !listen_bc_mc;
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_PS_OPTION_SET, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_tim_update(struct hif_node_st *hif_node, uint8_t vif_index, uint16_t aid, uint8_t tx_avail)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[4];

    send_buffer[0] = vif_index;
    send_buffer[1] = aid & 0xFF;
    send_buffer[2] = (aid >> 8) & 0xFF;
    send_buffer[3] = tx_avail;
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_TIM_UPDATE, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_rssi_thold_cfg(struct hif_node_st *hif_node, uint8_t vif_index, int8_t rssi_thold, uint8_t rssi_hyst)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[3];

    send_buffer[0] = vif_index;
    send_buffer[1] = rssi_thold;
    send_buffer[2] = rssi_hyst;
    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_RSSI_CFG, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_sta_rc_update(struct hif_node_st *hif_node, struct sta_rc_update_info *sta_rc_update)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_STA_RC_UPDATE, sta_rc_update, sizeof(struct sta_rc_update_info), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_msg_bss_color_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t bss_color, uint8_t enabled, uint8_t partial)
{
    uint8_t need_ack = 0;
    uint8_t send_buffer[5];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = vif_index;
    send_buffer[1] = bss_color & 0x3F;
    send_buffer[2] = !!enabled;
    send_buffer[2] |= (!!partial << 1);
    send_buffer[3] = 0;
    send_buffer[4] = 0;

    return zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_BSS_COLOR_UPDATE, send_buffer, sizeof(send_buffer), NULL, 0);
}

int zt_msg_tx_empty_get(struct hif_node_st *hif_node, uint8_t *state)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_normal(hif_node, need_ack, ZT_CORE_MSG_CMD_TX_EMPTY, NULL, 0, &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    *state = result;
    return 0;
}

