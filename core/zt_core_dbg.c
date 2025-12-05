// SPDX-License-Identifier: GPL-2.0-only
/*
 * debug communication
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */
#include <winsock2.h>
#include "ztop_mp.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_os_mem.h"
#include "zt_core_dbg.h"
#include "zt_core_msg.h"
#include "zt_log.h"

static struct rx_stat g_rx_stat;

struct param_cmd g_nss[] = {
	{"nss1", RRM_NSS_1},
	{"nss2", RRM_NSS_2},
};

struct param_cmd g_ltf[] = {
	{"1x", RRM_HE_LTF_3_2},
	{"2x", RRM_HE_LTF_6_4},
	{"4x", RRM_HE_LTF_12_8},
};

struct param_cmd g_gi_type[] = {
	{"long_gi", RRM_GI_LONG},
	{"short_gi",RRM_GI_SHORT},
	{"gi0",     RRM_GI_0_8},
	{"gi1",     RRM_GI_1_6},
	{"gi2",     RRM_GI_3_2},
};
struct param_cmd g_pre_type[] = {
	{"short",   RRM_PRE_TYPE_SHORT},
	{"long",    RRM_PRE_TYPE_LONG},
};

struct param_cmd g_legacy_rate[] = {
	{"1",   RRM_HW_RATE_1MBPS},
	{"2",   RRM_HW_RATE_2MBPS},
	{"5.5", RRM_HW_RATE_5_5MBPS},
	{"11",  RRM_HW_RATE_11MBPS},
	{"6",   RRM_HW_RATE_6MBPS},
	{"9",   RRM_HW_RATE_9MBPS},
	{"12",  RRM_HW_RATE_12MBPS},
	{"18",  RRM_HW_RATE_18MBPS},
	{"24",  RRM_HW_RATE_24MBPS},
	{"36",  RRM_HW_RATE_36MBPS},
	{"48",  RRM_HW_RATE_48MBPS},
	{"54",  RRM_HW_RATE_54MBPS}
};

struct param_cmd g_mcs[] = {
	{"mcs0",    RRM_HW_RATE_MCS_0},
	{"mcs1",    RRM_HW_RATE_MCS_1},
	{"mcs2",    RRM_HW_RATE_MCS_2},
	{"mcs3",    RRM_HW_RATE_MCS_3},
	{"mcs4",    RRM_HW_RATE_MCS_4},
	{"mcs5",    RRM_HW_RATE_MCS_5},
	{"mcs6",    RRM_HW_RATE_MCS_6},
	{"mcs7",    RRM_HW_RATE_MCS_7},
	{"mcs8",    RRM_HW_RATE_MCS_8},
	{"mcs9",    RRM_HW_RATE_MCS_9},
	{"mcs10",   RRM_HW_RATE_MCS_10},
	{"mcs11",   RRM_HW_RATE_MCS_11},
	{"mcs12",   RRM_HW_RATE_MCS_12},
	{"mcs13",   RRM_HW_RATE_MCS_13},
	{"mcs14",   RRM_HW_RATE_MCS_14},
	{"mcs15",   RRM_HW_RATE_MCS_15},
	{"mcs32",   RRM_HW_RATE_MCS_32},
};

struct param_cmd g_dcm[] = {
	{"dcm_en",  RRM_BOOL_TRUE},
	{"dcm_dis", RRM_BOOL_FALSE},
};

struct param_cmd g_format[] = {
	{"legacy_rate", RRM_FORMATMOD_NON_HT},
	{"11n",         RRM_FORMATMOD_HT_MF},
	{"11ac",        RRM_FORMATMOD_VHT},
	{"11ax_su",     RRM_FORMATMOD_HE_SU},
	{"11ax_ersu",   RRM_FORMATMOD_HE_ER}
};

struct param_cmd g_bandwidth_bw[] = {
	{"20m",     RRM_PHY_BW_20},
	{"40m",     RRM_PHY_BW_40},
	{"106tone", RRM_PHY_BW_106TONE},
	{"80m",     RRM_PHY_BW_80},
};

struct param_cmd g_fixed_or_auto[] = {
	{"fixrate",    RRM_CFG_FIXED_TYPE},
	{"autorate",    RRM_CFG_AUTO_TYPE},
	{"fixed",       RRM_CFG_FIXED_TYPE},
	{"auto",        RRM_CFG_AUTO_TYPE},
};

struct param_cmd g_fec_coding[] = {
	{"bcc",         RRM_BOOL_FALSE},
	{"ldpc",        RRM_BOOL_TRUE}
};

struct param_cmd g_dis_en[] = {
	{"disable",     RRM_BOOL_FALSE},
	{"enable",      RRM_BOOL_TRUE}
};

struct param_cmd g_prot_mode[] = {
	{"non",         RRM_PROT_MODE_NON},
	{"self_to_cts", RRM_PROT_MODE_SELF_CTS},
	{"rts_cts",     RRM_PROT_MODE_RTS_CTS}
};

BOOL ztop_rrm_cmd_parse(struct str_struct* str, struct param_cmd* cmd, int size, uint8_t* val)
{
	int idx;
	char* params;

	*val = 0;
	if (str->cur_para_idx >= str->params_cnt) {
		return FALSE;
	}
	params = str->params[str->cur_para_idx].str;

	for (idx = 0; idx < size; idx++) {
		if (ztop_strcmp(cmd->name, params) == 0) {
			*val = cmd->value;
			return TRUE;
		}
		cmd++;
	}
	return FALSE;
}

static int ztop_rrm_legacy_rate_parse(struct str_struct* str,
	struct rrm_cfg_rate_info* cfg_rate_info,
	uint8_t** out_buf, uint32_t* out_buf_len)
{
	uint8_t value;

	/*
	 *  legacy_rate
	 *  input param: {1 ~ 54 20m/40m/80m/160m/ short/long}
	 */
	if (str->cur_para_idx >= str->params_cnt) {
		ztop_log_err("rrm legacy_rate param idx %d err from input params param_cnt:%d\r\n",
			str->cur_para_idx, str->params_cnt);
		return -1;
	}

	/* mcs */
	if (ztop_rrm_cmd_parse(str, &g_legacy_rate[0],
		sizeof(g_legacy_rate) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm legacy_rate mcs param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.legacy.mcs = value;
	str->cur_para_idx++;

	/* bw */
	if (ztop_rrm_cmd_parse(str, &g_bandwidth_bw[0],
		sizeof(g_bandwidth_bw) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm legacy_rate bw idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.legacy.bw = value;
	str->cur_para_idx++;

	/* pre_type */
	if (ztop_rrm_cmd_parse(str, &g_pre_type[0],
		sizeof(g_pre_type) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm legacy pre_type idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.legacy.pre_type = value;
	str->cur_para_idx++;

	ztop_log_info("rrm rate_info legacy:: mcs:%d bw:%d pre_type:%d",
		cfg_rate_info->rate_info.legacy.mcs,
		cfg_rate_info->rate_info.legacy.bw,
		cfg_rate_info->rate_info.legacy.pre_type);

	return DRV_OK;
}

static int ztop_rrm_11n_rate_parse(struct str_struct* str,
	struct rrm_cfg_rate_info* cfg_rate_info,
	uint8_t** out_buf, uint32_t* out_buf_len)
{
	uint8_t value;
	/*
	*  11n
	*  input param: {mcs0~mcs15 mcs32 20m/40m short_gi/long_gi}
	*/
	if (str->cur_para_idx >= str->params_cnt) {
		ztop_log_err("rrm 11n param idx %d err from input params param_cnt:%d\r\n",
			str->cur_para_idx, str->params_cnt);
		return -1;
	}

	/* mcs */
	if (ztop_rrm_cmd_parse(str, &g_mcs[0],
		sizeof(g_mcs) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm 11n mcs param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.ht.mcs = value;
	str->cur_para_idx++;

	/* bw */
	if (ztop_rrm_cmd_parse(str, &g_bandwidth_bw[0],
		sizeof(g_bandwidth_bw) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm 11n bw param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.ht.bw = value;
	str->cur_para_idx++;

	/* short_gi/long_gi */
	if (ztop_rrm_cmd_parse(str, &g_gi_type[0],
		sizeof(g_gi_type) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm 11n gi param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.ht.gi = value;
	str->cur_para_idx++;

	ztop_log_info("rrm rate_info ht:: mcs:%d bw:%d gi:%d",
		cfg_rate_info->rate_info.ht.mcs,
		cfg_rate_info->rate_info.ht.bw,
		cfg_rate_info->rate_info.ht.gi);

	return DRV_OK;
}
static int ztop_rrm_11ac_rate_parse(struct str_struct* str,
	struct rrm_cfg_rate_info* cfg_rate_info,
	uint8_t** out_buf, uint32_t* out_buf_len)
{
	uint8_t value;

	/*
	 *  11ac
	 *  input param: {mcs0~mcs9 nss1/nss2 20m/40m/80m short_gi/long_gi}
	 */
	if (str->cur_para_idx >= str->params_cnt) {
		ztop_log_err("rrm 11ac param idx %d err from input params param_cnt:%d\r\n",
			str->cur_para_idx, str->params_cnt);
		return -1;
	}

	/* mcs */
	if (ztop_rrm_cmd_parse(str, &g_mcs[0],
		sizeof(g_mcs) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm 11ac param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.vht.mcs = value;
	str->cur_para_idx++;

	/* nss */
	if (ztop_rrm_cmd_parse(str, &g_nss[0],
		sizeof(g_nss) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm 11ac  param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.vht.nss = value;
	str->cur_para_idx++;

	/* bw */
	if (ztop_rrm_cmd_parse(str, &g_bandwidth_bw[0],
		sizeof(g_bandwidth_bw) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm bw param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.vht.bw = value;
	str->cur_para_idx++;

	/* short_gi/long_gi */
	if (ztop_rrm_cmd_parse(str, &g_gi_type[0],
		sizeof(g_gi_type) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm gi param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.vht.gi = value;
	str->cur_para_idx++;

	ztop_log_info("rrm rate_info vht:: mcs:%d bw:%d nss:%d gi:%d",
		cfg_rate_info->rate_info.vht.mcs,
		cfg_rate_info->rate_info.vht.bw,
		cfg_rate_info->rate_info.vht.nss,
		cfg_rate_info->rate_info.vht.gi);

	return DRV_OK;
}
static int ztop_rrm_11ax_rate_parse(struct str_struct* str,
	struct rrm_cfg_rate_info* cfg_rate_info,
	uint8_t** out_buf, uint32_t* out_buf_len)
{
	uint8_t value;
	/*
	 *  11ax_su/11ax_ersu
	 *  input param: {mcs0~mcs11 nss1/nss2 20m/40m/80m/106tone
	 *                  gi0/gi1/gi2 1x/2x/4x dcm_dis/dcm_en }
	 */
	if (str->cur_para_idx >= str->params_cnt) {
		ztop_log_err("rrm 11ax param idx %d err from input params param_cnt:%d\r\n",
			str->cur_para_idx, str->params_cnt);
		return -1;
	}

	/* mcs */
	if (ztop_rrm_cmd_parse(str, &g_mcs[0],
		sizeof(g_mcs) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm mcs param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.mcs = value;
	str->cur_para_idx++;

	/* nss */
	if (ztop_rrm_cmd_parse(str, &g_nss[0],
		sizeof(g_nss) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm nss param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.nss = value;
	str->cur_para_idx++;

	/* bw */
	if (ztop_rrm_cmd_parse(str, &g_bandwidth_bw[0],
		sizeof(g_bandwidth_bw) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm bw param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.bw = value;
	str->cur_para_idx++;

	/* gi */
	if (ztop_rrm_cmd_parse(str, &g_gi_type[0],
		sizeof(g_gi_type) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm gi param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.gi = value;
	str->cur_para_idx++;

	/* he_ltf:1x/2x/4x */
	if (ztop_rrm_cmd_parse(str, &g_ltf[0],
		sizeof(g_ltf) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm he_ltf param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.ltf = value;
	str->cur_para_idx++;

	/* dcm */
	if (ztop_rrm_cmd_parse(str, &g_dcm[0],
		sizeof(g_dcm) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm dcm param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	cfg_rate_info->rate_info.he.dcm = value;
	str->cur_para_idx++;

	ztop_log_info("rrm rate_info he:: mcs:%d bw:%d nss:%d gi:%d ltf:%d dcm:%d\r\n",
		cfg_rate_info->rate_info.he.mcs,
		cfg_rate_info->rate_info.he.bw,
		cfg_rate_info->rate_info.he.nss,
		cfg_rate_info->rate_info.he.gi,
		cfg_rate_info->rate_info.he.ltf,
		cfg_rate_info->rate_info.he.dcm);

	return DRV_OK;
}


static inline int zt_dbg_common_ctrl_cmd_no_param(struct hif_node_st* hif_node, uint16_t cmd)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, NULL, 0, &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

static inline int zt_dbg_common_ctrl_cmd_param(struct hif_node_st* hif_node, uint16_t cmd, uint8_t mode)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, &mode, sizeof(uint8_t), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_mp_mode_ctrl(struct hif_node_st* hif_node, uint8_t mode)
{
	return zt_dbg_common_ctrl_cmd_param(hif_node, ZT_CORE_DBG_MP_MODE, mode);
}

int zt_dbg_tx_start(struct hif_node_st* hif_node, uint8_t mode, struct fw_tx_info* fw_tx_info)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[sizeof(struct fw_tx_info) + 1] = { 0 };
    int ret = 0;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = mode;
    if (fw_tx_info != NULL)
        memcpy(&send_buffer[1], fw_tx_info, sizeof(struct fw_tx_info));

    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TX_START, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_tx_stop(struct hif_node_st* hif_node, uint8_t mode)
{
	return zt_dbg_common_ctrl_cmd_param(hif_node, ZT_CORE_DBG_TX_STOP, mode);
}

int zt_dbg_rx_start(struct hif_node_st* hif_node, uint8_t mode, uint8_t* mac)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[7];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = mode;
    memcpy(&send_buffer[1], mac, 6);
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RX_START, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_rx_stop(struct hif_node_st* hif_node, uint8_t mode)
{
	return zt_dbg_common_ctrl_cmd_param(hif_node, ZT_CORE_DBG_RX_STOP, mode);
}

int zt_dbg_trx_stat_get(struct hif_node_st* hif_node, struct trx_stat* trx_stat)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[sizeof(struct trx_stat) + 1];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_STAT_GET, NULL, 0, recv_buffer, sizeof(recv_buffer));
    ztop_log_info("sizeof(recv_buffer) = %d, ret = %d", sizeof(recv_buffer),ret);
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    trx_stat->mac_tx_count = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
                             (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    trx_stat->phy_tx_count = (((uint32_t)recv_buffer[8]) << 24) | (((uint32_t)recv_buffer[7]) << 16) |
                             (((uint32_t)recv_buffer[6]) << 8) | (((uint32_t)recv_buffer[5]) << 0);
    trx_stat->mac_rx_ok_count = (((uint32_t)recv_buffer[12]) << 24) | (((uint32_t)recv_buffer[11]) << 16) |
                                (((uint32_t)recv_buffer[10]) << 8) | (((uint32_t)recv_buffer[9]) << 0);
    trx_stat->mac_rx_err_count = (((uint32_t)recv_buffer[16]) << 24) | (((uint32_t)recv_buffer[15]) << 16) |
                                 (((uint32_t)recv_buffer[14]) << 8) | (((uint32_t)recv_buffer[13]) << 0);
    trx_stat->phy_rx_ok_count = (((uint32_t)recv_buffer[20]) << 24) | (((uint32_t)recv_buffer[19]) << 16) |
                                (((uint32_t)recv_buffer[18]) << 8) | (((uint32_t)recv_buffer[17]) << 0);
    trx_stat->phy_rx_err_count = (((uint32_t)recv_buffer[24]) << 24) | (((uint32_t)recv_buffer[23]) << 16) |
                                 (((uint32_t)recv_buffer[22]) << 8) | (((uint32_t)recv_buffer[21]) << 0);
    trx_stat->mac_tx_count = le32_to_cpu(trx_stat->mac_tx_count);
    trx_stat->phy_tx_count = le32_to_cpu(trx_stat->phy_tx_count);
    trx_stat->mac_rx_ok_count = le32_to_cpu(trx_stat->mac_rx_ok_count);
    trx_stat->mac_rx_err_count = le32_to_cpu(trx_stat->mac_rx_err_count);
    trx_stat->phy_rx_ok_count = le32_to_cpu(trx_stat->phy_rx_ok_count);
    trx_stat->phy_rx_err_count = le32_to_cpu(trx_stat->phy_rx_err_count);

    return 0;
}

int zt_dbg_trx_stat_reset(struct hif_node_st* hif_node)
{
	return zt_dbg_common_ctrl_cmd_no_param(hif_node, ZT_CORE_DBG_TRX_STAT_RESET);
}

int zt_dbg_trx_ctrl(struct hif_node_st* hif_node, uint8_t rf_ch, uint8_t mode, uint8_t state)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[3];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = rf_ch;
    send_buffer[1] = mode;
    send_buffer[2] = state;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_CTRL, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_xtal_freq_cal_set(struct hif_node_st* hif_node, uint16_t value)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[2];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = value & 0xFF;
    send_buffer[1] = (value >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_XTAL_FREQ_CAL_SET, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

static inline int zt_dbg_uint16_value_get(struct hif_node_st* hif_node, uint16_t cmd, uint16_t* pvalue)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[3];
    uint16_t value;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, NULL, 0, recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    value = ((((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0));
    *pvalue = le16_to_cpu(value);
    return 0;
}

int zt_dbg_xtal_freq_cal_get(struct hif_node_st* hif_node, uint16_t* pvalue)
{
	return zt_dbg_uint16_value_get(hif_node, ZT_CORE_DBG_XTAL_FREQ_CAL_GET, pvalue);
}

int zt_dbg_temperature_get(struct hif_node_st* hif_node, uint16_t* pvalue)
{
	return zt_dbg_uint16_value_get(hif_node, ZT_CORE_DBG_TEMPERATUTE_GET, pvalue);
}

static inline int __zt_dbg_common_wifi_read(struct hif_node_st* hif_node, uint16_t cmd, uint32_t addr, uint8_t* buffer, uint32_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[8];
    uint32_t length;
    int ret;
    uint8_t* recv_buffer;
#define ZT_DBG_WIFI_READ_ANS_LEN   (1 + 4 + len)

    if (len > 512)
        return -1;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    recv_buffer = zt_kzalloc(ZT_DBG_WIFI_READ_ANS_LEN);
    if (recv_buffer == NULL)
        return -5;

    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = (addr >> 16) & 0xFF;
    send_buffer[3] = (addr >> 24) & 0xFF;
    send_buffer[4] = len & 0xFF;
    send_buffer[5] = (len >> 8) & 0xFF;
    send_buffer[6] = (len >> 16) & 0xFF;
    send_buffer[7] = (len >> 24) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, send_buffer, sizeof(send_buffer), recv_buffer, ZT_DBG_WIFI_READ_ANS_LEN);
    if (ret <= 0) {
        zt_kfree(recv_buffer);
        return -1;
    }

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_kfree(recv_buffer);
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
    	(((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    length = le32_to_cpu(length);
    if (length > len) {
        zt_kfree(recv_buffer);
        return -1;
    }

    memcpy(buffer, &recv_buffer[5], length);
    zt_kfree(recv_buffer);
    return length;
#undef ZT_DBG_WIFI_READ_ANS_LEN
}

int zt_dbg_wifi_reg_read(struct hif_node_st* hif_node, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return __zt_dbg_common_wifi_read(hif_node, ZT_CORE_DBG_WIFI_REG_READ, addr, buffer, len);
}

int zt_dbg_wifi_mem_read(struct hif_node_st* hif_node, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return __zt_dbg_common_wifi_read(hif_node, ZT_CORE_DBG_WIFI_MEM_READ, addr, buffer, len);
}

static inline int zt_dbg_common_wifi_write(struct hif_node_st* hif_node, uint16_t cmd, uint32_t addr, uint8_t* buffer, uint32_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[5];
    uint32_t length;
    int ret;
    uint8_t* send_buffer;
#define ZT_DBG_WIFI_WRITE_ASK_LEN   (4 + 4 + len)

    if (len > 512)
        return -1;

    send_buffer = zt_kzalloc(ZT_DBG_WIFI_WRITE_ASK_LEN);
    if (send_buffer == NULL)
        return -5;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = (addr >> 16) & 0xFF;
    send_buffer[3] = (addr >> 24) & 0xFF;
    send_buffer[4] = len & 0xFF;
    send_buffer[5] = (len >> 8) & 0xFF;
    send_buffer[6] = (len >> 16) & 0xFF;
    send_buffer[7] = (len >> 24) & 0xFF;
    memcpy(&send_buffer[8], buffer, len);
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, send_buffer, ZT_DBG_WIFI_WRITE_ASK_LEN, recv_buffer, sizeof(recv_buffer));
    zt_kfree(send_buffer);
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
             (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    return le32_to_cpu(length);
#undef ZT_DBG_WIFI_WRITE_ASK_LEN
}

int zt_dbg_wifi_reg_write(struct hif_node_st* hif_node, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_dbg_common_wifi_write(hif_node, ZT_CORE_DBG_WIFI_REG_WRITE, addr, buffer, len);
}

int zt_dbg_wifi_mem_write(struct hif_node_st* hif_node, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_dbg_common_wifi_write(hif_node, ZT_CORE_DBG_WIFI_MEM_WRITE, addr, buffer, len);
}

int zt_dbg_phy_reg_read(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[4];
    uint16_t length;
    int ret;
    uint8_t* recv_buffer;
#define ZT_DBG_PHY_REG_READ_ANS_LEN   (1 + 2 + len)

    if (len > 512)
    	return -1;

    recv_buffer = zt_kzalloc(ZT_DBG_PHY_REG_READ_ANS_LEN);
    if (recv_buffer == NULL)
    	return -5;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = len & 0xFF;
    send_buffer[3] = (len >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_REG_READ, send_buffer, sizeof(send_buffer), recv_buffer, ZT_DBG_PHY_REG_READ_ANS_LEN);
    if (ret <= 0) {
        zt_kfree(recv_buffer);
        return -1;
    }

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_kfree(recv_buffer);
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    length = le16_to_cpu(length);
    if (length > len) {
        zt_kfree(recv_buffer);
        return -1;
    }

    memcpy(buffer, &recv_buffer[3], length);
    zt_kfree(recv_buffer);
    return length;
#undef ZT_DBG_PHY_REG_READ_ANS_LEN
}

int zt_dbg_phy_reg_write(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[3];
    uint16_t length;
    int ret;
    uint8_t* send_buffer;
#define ZT_DBG_PHY_REG_WRITE_ASK_LEN   (2 + 2 + len)

    if (len > 512)
        return -1;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer = zt_kzalloc(ZT_DBG_PHY_REG_WRITE_ASK_LEN);
    if (send_buffer == NULL)
        return -5;

    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = len & 0xFF;
    send_buffer[3] = (len >> 8) & 0xFF;
    memcpy(&send_buffer[4], buffer, len);
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_REG_WRITE, send_buffer, ZT_DBG_PHY_REG_WRITE_ASK_LEN, recv_buffer, sizeof(recv_buffer));
    zt_kfree(send_buffer);
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    return le16_to_cpu(length);
#undef ZT_DBG_PHY_REG_WRITE_ASK_LEN
}

int zt_dbg_efuse_free_physpace_get(struct hif_node_st* hif_node, uint16_t* size)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[3];
    uint16_t length;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_EFUSR_FREE_PHYSPACE_GET, NULL, 0, recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }
    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    *size = le16_to_cpu(length);
    return 0;
}

static inline int __zt_dbg_common_efuse_read(struct hif_node_st* hif_node, uint16_t cmd, uint16_t addr, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[4];
    uint16_t length;
    int ret;
    uint8_t* recv_buffer;
#define ZT_DBG_EFUSE_READ_ANS_LEN   (1 + 2 + len)

    if (len > 512)
        return -1;

    recv_buffer = zt_kzalloc(ZT_DBG_EFUSE_READ_ANS_LEN);
    if (recv_buffer == NULL)
        return -5;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = len & 0xFF;
    send_buffer[3] = (len >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, send_buffer, sizeof(send_buffer), recv_buffer, ZT_DBG_EFUSE_READ_ANS_LEN);
    if (ret <= 0) {
        zt_kfree(recv_buffer);
        return -1;
    }

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_kfree(recv_buffer);
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    length = le16_to_cpu(length);
    if (length > len) {
        zt_kfree(recv_buffer);
        return -1;
    }

    memcpy(buffer, &recv_buffer[3], length);
    zt_kfree(recv_buffer);
    return length;
#undef ZT_DBG_EFUSE_READ_ANS_LEN
}

static inline int __zt_dbg_common_efuse_write(struct hif_node_st* hif_node, uint16_t cmd, uint16_t addr, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[3];
    uint16_t length;
    int ret;
    uint8_t* send_buffer;
#define ZT_DBG_EFUSE_WRITE_ASK_LEN   (2 + 2 + len)

    if (len > 512)
        return -1;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer = zt_kzalloc(ZT_DBG_EFUSE_WRITE_ASK_LEN);
    if (send_buffer == NULL)
        return -5;

    send_buffer[0] = addr & 0xFF;
    send_buffer[1] = (addr >> 8) & 0xFF;
    send_buffer[2] = len & 0xFF;
    send_buffer[3] = (len >> 8) & 0xFF;
    memcpy(&send_buffer[4], buffer, len);
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, cmd, send_buffer, ZT_DBG_EFUSE_WRITE_ASK_LEN, recv_buffer, sizeof(recv_buffer));
    zt_kfree(send_buffer);
    if (ret != sizeof(recv_buffer))
        return ret;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    return le16_to_cpu(length);
#undef ZT_DBG_EFUSE_WRITE_ASK_LEN
}

int zt_dbg_efuse_logic_read(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	//ztop_log_info("zt_dbg_efuse_logic_read addr %x\n",addr);
	return __zt_dbg_common_efuse_read(hif_node, ZT_CORE_DBG_EFUSE_LOGIC_READ, addr, buffer, len);
}

int zt_dbg_efuse_logic_write(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	//ztop_log_info("zt_dbg_efuse_logic_write addr %x\n", addr);
	return __zt_dbg_common_efuse_write(hif_node, ZT_CORE_DBG_EFUSE_LOGIC_WRITE, addr, buffer, len);
}

int zt_dbg_efuse_physical_read(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return __zt_dbg_common_efuse_read(hif_node, ZT_CORE_DBG_EFUSE_PHYSICAL_READ, addr, buffer, len);
}

int zt_dbg_efuse_physical_write(struct hif_node_st* hif_node, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return __zt_dbg_common_efuse_write(hif_node, ZT_CORE_DBG_EFUSE_PHYSICAL_WRITE, addr, buffer, len);
}

int zt_dbg_efuse_get(struct hif_node_st* hif_node, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[3];
    uint16_t length;
    int ret;
    uint8_t* recv_buffer;
#define ZT_DBG_EFUSE_GET_ANS_LEN   (1 + 2 + len)

    recv_buffer = zt_kzalloc(ZT_DBG_EFUSE_GET_ANS_LEN);
    if (recv_buffer == NULL)
        return -5;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = sub_cmd;
    send_buffer[1] = len & 0xFF;
    send_buffer[2] = (len >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_EFUSE_GET, send_buffer, sizeof(send_buffer), recv_buffer, ZT_DBG_EFUSE_GET_ANS_LEN);
    if (ret <= 0) {
        zt_kfree(recv_buffer);
        return -1;
    }

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_kfree(recv_buffer);
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    length = le16_to_cpu(length);
    if (length > len) {
        zt_kfree(recv_buffer);
        return -1;
    }

    memcpy(buffer, &recv_buffer[3], length);
    zt_kfree(recv_buffer);
    return length;
#undef ZT_DBG_EFUSE_GET_ANS_LEN
}

int zt_dbg_efuse_set(struct hif_node_st* hif_node, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[3];
    uint16_t length;
    int ret;
    uint8_t* send_buffer;
#define ZT_DBG_EFUSE_SET_ASK_LEN   (1 + 2 + len)

    send_buffer = zt_kzalloc(ZT_DBG_EFUSE_SET_ASK_LEN);
    if (send_buffer == NULL)
        return -5;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = sub_cmd;
    send_buffer[1] = len & 0xFF;
    send_buffer[2] = (len >> 8) & 0xFF;
    memcpy(&send_buffer[3], buffer, len);
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_EFUSE_SET, send_buffer, ZT_DBG_EFUSE_SET_ASK_LEN, recv_buffer, sizeof(recv_buffer));
    zt_kfree(send_buffer);
    if (ret != sizeof(recv_buffer))
        return ret;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    length = (((uint16_t)recv_buffer[2]) << 8) | (((uint16_t)recv_buffer[1]) << 0);
    ztop_log_info("efuse length = %d", length);
    return le16_to_cpu(length);
#undef ZT_DBG_EFUSE_SET_ASK_LEN
}

int zt_dbg_rf_ctrl_mode_set(struct hif_node_st* hif_node, uint8_t mode)
{
	return zt_dbg_common_ctrl_cmd_param(hif_node, ZT_CORE_DBG_RF_CTRL_MODE, mode);
}

int zt_dbg_rf_gain_set(struct hif_node_st* hif_node, uint8_t band, uint8_t gain_type,
	uint8_t rf_ch_idx, int8_t gain_value, uint8_t ctrl_type)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[5];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = band;
    send_buffer[1] = gain_type;
    send_buffer[2] = rf_ch_idx;
    send_buffer[3] = gain_value;
    send_buffer[4] = ctrl_type;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_GAIN_SET, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_rf_single_tone_gen(struct hif_node_st* hif_node, struct rf_single_tone_info* single_tone)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[5];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = single_tone->tone_idx;
    send_buffer[1] = single_tone->amp & 0xFF;
    send_buffer[2] = (single_tone->amp >> 8) & 0xFF;
    send_buffer[3] = single_tone->freq & 0xFF;
    send_buffer[4] = (single_tone->freq >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_SINGLE_TONE_GEN, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
    	return -1;

    if (result != 0x00) {
    	zt_msg_error_handler(result);
    	return -result;
    }

    return 0;
}

int zt_dbg_rf_tone_detect_param_set(struct hif_node_st* hif_node, uint8_t tone_idx, uint16_t detect_freq)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[3];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = tone_idx;
    send_buffer[1] = detect_freq & 0xFF;
    send_buffer[2] = (detect_freq >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_TONE_DECT_PARAM, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_rf_tone_detect_value_get(struct hif_node_st* hif_node, struct rf_detect_tone_pos* detect_pos, struct rf_detect_tone_value* detect_value)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[4];
    uint8_t recv_buffer[9];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = detect_pos->rf_ch_idx;
    send_buffer[1] = detect_pos->tone_idx;
    send_buffer[2] = detect_pos->path_type;
    send_buffer[3] = detect_pos->det_pos;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_TONE_DECT_POS, send_buffer, sizeof(send_buffer), &recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
    	return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
    	zt_msg_error_handler(result);
    	return -result;
    }

    detect_value->acc_i = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
                          (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    detect_value->acc_q = (((uint32_t)recv_buffer[8]) << 24) | (((uint32_t)recv_buffer[7]) << 16) |
                          (((uint32_t)recv_buffer[6]) << 8) | (((uint32_t)recv_buffer[5]) << 0);
    detect_value->acc_i = le32_to_cpu(detect_value->acc_i);
    detect_value->acc_i = le32_to_cpu(detect_value->acc_i);
    return 0;
}

int zt_dbg_rf_tone_tpc_config(struct hif_node_st* hif_node, int8_t power)
{
	return 0;
}

int zt_dbg_rf_cali(struct hif_node_st* hif_node, struct rf_cali_info* cali_info)
{
    uint8_t need_ack = 0;
    uint8_t pos;
    uint8_t result = 0;
    uint8_t send_buffer[sizeof(struct rf_cali_info)];
    int ret;
    int i;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = cali_info->cali_type;
    send_buffer[1] = cali_info->cmd_idx;
    pos = 2;
    for (i = 0; i < CALI_PARAM_NUM; i++) {
        send_buffer[pos++] = cali_info->params[i] & 0xFF;
        send_buffer[pos++] = (cali_info->params[i] >> 8) & 0xFF;
        send_buffer[pos++] = (cali_info->params[i] >> 16) & 0xFF;
        send_buffer[pos++] = (cali_info->params[i] >> 24) & 0xFF;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_CAL, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_rate_info_config(struct hif_node_st* hif_node, struct rate_info_cfg* rate_info_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_RATE_INFO_CFG, rate_info_cfg, sizeof(struct rate_info_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_fec_coding_config(struct hif_node_st* hif_node, struct fec_coding_cfg* fec_coding_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_FEC_CODING_CFG, fec_coding_cfg, sizeof(struct fec_coding_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_ntx_antanset_config(struct hif_node_st* hif_node, struct ntx_antanset_cfg* ntx_antanset_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_NTX_ANTANSET_CFG, ntx_antanset_cfg, sizeof(struct ntx_antanset_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_tpc_code_config(struct hif_node_st* hif_node, struct tpc_code_cfg* tpc_code_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_TPC_CODE_CFG, tpc_code_cfg, sizeof(struct tpc_code_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_prot_mode_config(struct hif_node_st* hif_node, struct prot_mode_cfg* prot_mode_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_PROT_MODE_CFG, prot_mode_cfg, sizeof(struct prot_mode_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_rrm_debug_config(struct hif_node_st* hif_node, struct rrm_debug_cfg* rrm_debug_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_DEBUG_LEVEL_CFG, rrm_debug_cfg, sizeof(struct rrm_debug_cfg), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_tracelog_level_get(struct hif_node_st* hif_node, uint16_t compo_id, uint32_t* plevel)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[2];
    uint8_t recv_buffer[5];
    uint32_t level;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = compo_id & 0xFF;
    send_buffer[1] = (compo_id >> 8) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_LOG_LEVEL_GET, send_buffer, sizeof(send_buffer), recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    level = ((((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
            (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1])));
    *plevel = le32_to_cpu(level);
    return 0;
}

int zt_dbg_tracelog_level_set(struct hif_node_st* hif_node, uint16_t compo_id, uint32_t level)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[6];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    send_buffer[0] = compo_id & 0xFF;
    send_buffer[1] = (compo_id >> 8) & 0xFF;
    send_buffer[2] = level & 0xFF;
    send_buffer[3] = (level >> 8) & 0xFF;
    send_buffer[4] = (level >> 16) & 0xFF;
    send_buffer[5] = (level >> 24) & 0xFF;
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_LOG_LEVEL_SET, send_buffer, sizeof(send_buffer), &result, sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_tracelog_statis_get(struct hif_node_st* hif_node, struct zt_trace_statis* trace_statis)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[sizeof(struct zt_trace_statis) + 1];
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_LOG_STATIS_GET, NULL, 0, recv_buffer, sizeof(recv_buffer));
    if (ret != sizeof(recv_buffer))
        return -1;

    result = recv_buffer[0];
    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    trace_statis->cur_trace_sn = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
                                 (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    trace_statis->cur_trace_lost_nums = (((uint32_t)recv_buffer[8]) << 24) | (((uint32_t)recv_buffer[7]) << 16) |
                                 (((uint32_t)recv_buffer[6]) << 8) | (((uint32_t)recv_buffer[5]) << 0);
    trace_statis->cur_trace_sn = le32_to_cpu(trace_statis->cur_trace_sn);
    trace_statis->cur_trace_lost_nums = le32_to_cpu(trace_statis->cur_trace_lost_nums);

    return 0;
}


int zt_dbg_always_test_config(struct hif_node_st* hif_node, struct always_cfg* always_cfg)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    int ret;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_TEST, always_cfg, sizeof(struct always_cfg), &result,
        sizeof(uint8_t));
    if (ret != sizeof(uint8_t))
        return -1;

    if (result != 0x00) {
        zt_msg_error_handler(result);
        return -result;
    }

    return 0;
}

int zt_dbg_ctrl_tsensor_handle(struct hif_node_st* hif_node, uint8_t enable)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    struct ctrl_set_req* req = (struct ctrl_set_req*)malloc(sizeof(struct ctrl_set_req));
    ztop_log_info("zt_dbg_ctrl_tsensor_handle enable = %d\n", enable);
    req->mode = enable;
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    return zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TSENSOR_SET, req, sizeof(req), &result, sizeof(uint8_t));
}


int ztop_msg_rx_per_set(struct hif_node_st* hif_node, uint32_t rx_pkt_total_cnt, struct rx_per_stat* per_stat)
{
    uint8_t need_ack = 0;
    //struct rx_per_set_req* req = (struct rx_per_set_req*)malloc(sizeof(struct rx_per_set_req));
    struct rx_per_set_cfm req_cfm;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    //req->rx_pkt_total_cnt = rx_pkt_total_cnt;
    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RX_PER_SET, &rx_pkt_total_cnt, sizeof(uint32_t), (uint8_t*)&req_cfm, sizeof(req_cfm));
    ztop_log_info("ret = %d\n", ret);

    if (ret < 0) {
        ztop_log_info("rx per set fail\r\n");
        return -1;
    }

    if (req_cfm.status != 0) {
        ztop_log_info("rx per set status[%u] err\r\n", req_cfm.status);
        return -1;
    }

    per_stat->mac_rx_ok_count = req_cfm.mac_rx_ok_count;
    per_stat->rx_per = req_cfm.rx_per;
    ztop_log_info("per_stat->mac_rx_ok_count = %d\r\n", per_stat->mac_rx_ok_count);
    ztop_log_info("per_stat->rx_per = %d\r\n", per_stat->rx_per);

    return 0;
}


int ztop_msg_rf_cal(struct hif_node_st* hif_node, struct rf_cal_info_req* cal_req)
{
    int i;
    uint8_t need_ack = 0;
    struct rf_cal_info_req* req = (struct rf_cal_info_req*)malloc(sizeof(struct rf_cal_info_req));
    struct rf_cal_info_cfm req_cfm;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    req->cal_type = cal_req->cal_type;
    req->cmd_idx = cal_req->cmd_idx;
    for (i = 0; i < CAL_PARAM_MAX_NUM; i++) {
        req->params[i] = cpu_to_le32(cal_req->params[i]);
    }

    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RF_CAL, req, sizeof(req), &req_cfm, sizeof(req_cfm));
    ztop_log_err("ret = %d\r\n", ret);
    if (ret < 0) {
        ztop_log_err("rf cal msg fail\r\n");
        return -1;
    }
    ztop_log_err("req_cfm.status = %x\r\n", req_cfm.status);
    if (req_cfm.status != 0) {
        ztop_log_err("rf cal status[%u] err\r\n", req_cfm.status);
        return -1;
    }

    return 0;
}


int ztop_msg_trx_stat_get(struct hif_node_st* hif_node, struct trx_stat* trx_stat)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer[sizeof(struct trx_stat) + 1];

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_STAT_GET, result, sizeof(uint8_t), &recv_buffer, sizeof(recv_buffer));

    if (ret < 0) {
        ztop_log_err("ztop_msg_trx_stat_get fail\r\n");
        return -1;
    }

    result = recv_buffer[0];
    if (result != 0) {
        ztop_log_err("trx stat get status[%u] err\r\n", result);
        return -1;
    }

    trx_stat->mac_tx_count = (((uint32_t)recv_buffer[4]) << 24) | (((uint32_t)recv_buffer[3]) << 16) |
        (((uint32_t)recv_buffer[2]) << 8) | (((uint32_t)recv_buffer[1]) << 0);
    trx_stat->phy_tx_count = (((uint32_t)recv_buffer[8]) << 24) | (((uint32_t)recv_buffer[7]) << 16) |
        (((uint32_t)recv_buffer[6]) << 8) | (((uint32_t)recv_buffer[5]) << 0);
    trx_stat->mac_rx_ok_count = (((uint32_t)recv_buffer[12]) << 24) | (((uint32_t)recv_buffer[11]) << 16) |
        (((uint32_t)recv_buffer[10]) << 8) | (((uint32_t)recv_buffer[9]) << 0);
    trx_stat->mac_rx_err_count = (((uint32_t)recv_buffer[16]) << 24) | (((uint32_t)recv_buffer[15]) << 16) |
        (((uint32_t)recv_buffer[14]) << 8) | (((uint32_t)recv_buffer[13]) << 0);
    trx_stat->phy_rx_ok_count = (((uint32_t)recv_buffer[20]) << 24) | (((uint32_t)recv_buffer[19]) << 16) |
        (((uint32_t)recv_buffer[18]) << 8) | (((uint32_t)recv_buffer[17]) << 0);
    trx_stat->phy_rx_err_count = (((uint32_t)recv_buffer[24]) << 24) | (((uint32_t)recv_buffer[23]) << 16) |
        (((uint32_t)recv_buffer[22]) << 8) | (((uint32_t)recv_buffer[21]) << 0);
    trx_stat->mac_tx_count = le32_to_cpu(trx_stat->mac_tx_count);
    trx_stat->phy_tx_count = le32_to_cpu(trx_stat->phy_tx_count);
    trx_stat->mac_rx_ok_count = le32_to_cpu(trx_stat->mac_rx_ok_count);
    trx_stat->mac_rx_err_count = le32_to_cpu(trx_stat->mac_rx_err_count);
    trx_stat->phy_rx_ok_count = le32_to_cpu(trx_stat->phy_rx_ok_count);
    trx_stat->phy_rx_err_count = le32_to_cpu(trx_stat->phy_rx_err_count);

    return 0;
}


int ztop_msg_trx_stat_reset(struct hif_node_st* hif_node, uint8_t* val)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t recv_buffer = malloc(sizeof(uint8_t));

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_STAT_RESET, NULL, 0, &recv_buffer, sizeof(recv_buffer));

    if (ret < 0) {
        ztop_log_err("ztop_msg_trx_stat_reset fail\r\n");
        return -1;
    }

    result = recv_buffer;
    if (result != 0) {
        ztop_log_err("trx stat reset status[%u] err\r\n", result);
        return -1;
    }

    return 0;
}
uint32_t ztop_rx_mpdu_cnt_get(void)
{
	uint8_t i;
	struct rx_stat* stat = &g_rx_stat;
	uint32_t rx_mpdu_cnt = 0;

	for (i = 0; i < ZTOP_RX_MPDU_LEN; i++) {
		rx_mpdu_cnt += stat->rx_mpdu_len[i];
	}

	return rx_mpdu_cnt;
}

void ztop_rx_stat_clear(void)
{
	struct rx_stat* stat = &g_rx_stat;

	ztop_memset(stat, 0, sizeof(*stat));
}




int ztop_rrm_cfg_macbyp_tx_handle(struct str_struct* str, struct macbyp_tx_param* tx_param)
{
	struct rrm_cfg_rate_info cfg_rate_info;
	uint8_t value;
	uint8_t ret = 0;

	/* param: legacy_rate/11n/11ac/11ax_su/11ax_ersu */
	if (ztop_rrm_cmd_parse(str, &g_format[0],
		sizeof(g_format) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}
	tx_param->format_mode = value;
	str->cur_para_idx++;

	switch (tx_param->format_mode) {
	case RRM_FORMATMOD_NON_HT:
		ztop_log_err("RRM_FORMATMOD_NON_HT\n");
		ret = ztop_rrm_legacy_rate_parse(str, &cfg_rate_info, NULL, NULL);
		tx_param->mcs = cfg_rate_info.rate_info.legacy.mcs;
		tx_param->bw = cfg_rate_info.rate_info.legacy.bw;
		tx_param->pre_type = cfg_rate_info.rate_info.legacy.pre_type;
		break;
	case RRM_FORMATMOD_HT_MF:
		ztop_log_err("RRM_FORMATMOD_HT_MF\n");
		ret = ztop_rrm_11n_rate_parse(str, &cfg_rate_info, NULL, NULL);
		tx_param->mcs = cfg_rate_info.rate_info.ht.mcs;
		tx_param->bw = cfg_rate_info.rate_info.ht.bw;
		tx_param->gi = cfg_rate_info.rate_info.ht.gi;
		break;
	case RRM_FORMATMOD_VHT:
		ztop_log_err("RRM_FORMATMOD_VHT\n");
		ret = ztop_rrm_11ac_rate_parse(str, &cfg_rate_info, NULL, NULL);
		tx_param->mcs = cfg_rate_info.rate_info.vht.mcs;
		tx_param->bw = cfg_rate_info.rate_info.vht.bw;
		tx_param->nss = cfg_rate_info.rate_info.vht.nss;
		tx_param->gi = cfg_rate_info.rate_info.vht.gi;
		break;
	case RRM_FORMATMOD_HE_SU:
	case RRM_FORMATMOD_HE_ER:
		ztop_log_err("RRM_FORMATMOD_HE_SU | RRM_FORMATMOD_HE_ER\n");
		ret = ztop_rrm_11ax_rate_parse(str, &cfg_rate_info, NULL, NULL);
		tx_param->mcs = cfg_rate_info.rate_info.he.mcs;
		tx_param->bw = cfg_rate_info.rate_info.he.bw;
		tx_param->nss = cfg_rate_info.rate_info.he.nss;
		tx_param->gi = cfg_rate_info.rate_info.he.gi;
		tx_param->ltf = cfg_rate_info.rate_info.he.ltf;
		tx_param->dcm = cfg_rate_info.rate_info.he.dcm;
		break;
	default:
		return -1;
	}

	if (ztop_rrm_cmd_parse(str, &g_fec_coding[0],
		sizeof(g_fec_coding) / sizeof(struct param_cmd), &value) == false) {
		ztop_log_err("rrm param idx %d err from input params:%s param_cnt:%d\r\n",
			str->cur_para_idx, str->params[str->cur_para_idx].str, str->params_cnt);
		return -1;
	}

	tx_param->fec_coding = value;
	str->cur_para_idx++;

	return ret;
}

