/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * driver and the firmware communication
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT_CORE_MSG_H__
#define __ZT_CORE_MSG_H__

#include "products.h"

#define simple_strtoul strtoul

#define ZT_CMD_PROTOCOL_MAJOR		1
#define ZT_CMD_PROTOCOL_MINOR		31
#define ZT_CMD_PROTOCOL_VERSION    (((uint16_t)ZT_CMD_PROTOCOL_MAJOR << 8) | ZT_CMD_PROTOCOL_MINOR)

#define USER_MAX_PARAM_CNT  (32)

enum ZT_CORE_MSG_CMD {
	ZT_CORE_MSG_CMD_RESET			  = 0,
	ZT_CORE_MSG_CMD_START			  = 2,
	ZT_CORE_MSG_CMD_VERSION			  = 4,
	ZT_CORE_MSG_CMD_IF_ADD			  = 6,
	ZT_CORE_MSG_CMD_IF_REMOVE		  = 8,
	ZT_CORE_MSG_CMD_STA_ADD			  = 10,
	ZT_CORE_MSG_CMD_STA_DEL			  = 12,
	ZT_CORE_MSG_CMD_CHANNEL_SET		  = 16,
	ZT_CORE_MSG_CMD_DTIM_SET          = 18,
	ZT_CORE_MSG_CMD_BEACON_INT_SET    = 20,
	ZT_CORE_MSG_CMD_BASIC_RATE_SET    = 22,
	ZT_CORE_MSG_CMD_BSSID_SET         = 24,
	ZT_CORE_MSG_CMD_EDCA_SET		  = 26,
	ZT_CORE_MSG_CMD_VIF_STATE_SET     = 30,
	ZT_CORE_MSG_CMD_SLOTTIME_SET      = 32,
	ZT_CORE_MSG_CMD_IDLE_SET		  = 34,
	ZT_CORE_MSG_CMD_KEY_ADD           = 36,
	ZT_CORE_MSG_CMD_kEY_DEL           = 38,
	ZT_CORE_MSG_CMD_BA_ADD            = 40,
	ZT_CORE_MSG_CMD_BA_DEL		      = 42,
	ZT_CORE_MSG_CMD_POWER_SET         = 44,
	ZT_CORE_MSG_CMD_PS_MODE_SET       = 48,
	ZT_CORE_MSG_CMD_PS_OPTION_SET     = 50,
	ZT_CORE_MSG_CMD_TIM_UPDATE        = 66,
	ZT_CORE_MSG_CMD_RSSI_CFG          = 76,
	ZT_CORE_MSG_CMD_BSS_COLOR_UPDATE  = 90,

	ZT_CORE_MSG_CMD_EFUSE_READ        = 256,
	ZT_CORE_MSG_CMD_BUFFER_INFO_GET   = 258,
	ZT_CORE_MSG_CMD_SCAN              = 260,
	ZT_CORE_MSG_CMD_STA_RC_UPDATE     = 262,
	ZT_CORE_MSG_CMD_TX_EMPTY          = 264,

	ZT_CORE_MSG_CMD_SUSPEND           = 270,
	ZT_CORE_MSG_CMD_RESUME            = 272,
};

enum ZT_VIF_TYPE {
	ZT_VIF_TYPE_STA             = 0,
	ZT_VIF_TYPE_IBSS            = 1,
	ZT_VIF_TYPE_AP              = 2,
	ZT_VIF_TYPE_MESH_POINT      = 3,
	ZT_VIF_TYPE_MONITOR         = 4
};

enum ZT_BA_TYPE {
	ZT_BA_AMGT_TX               = 0,
	ZT_BA_AMGT_RX				= 1
};

enum ZT_CHANNEL_WIDTH {
	ZT_CHAN_BW_20,
	ZT_CHAN_BW_40,
	ZT_CHAN_BW_80,
	ZT_CHAN_BW_160,
	ZT_CHAN_BW_80P80,
	ZT_CHAN_BW_OTHER
};

enum ZT_CHANNEL_FLAGS {
	ZT_CHAN_NO_IR               = (1 << 0),
	ZT_CHAN_DISABLED            = (1 << 1),
	ZT_CHAN_RADAR               = (1 << 2)
};

enum ZT_MAC_CIPHER_SUITE {
	ZT_MAC_CIPHER_WEP40         = 0,
	ZT_MAC_CIPHER_TKIP          = 1,
	ZT_MAC_CIPHER_CCMP          = 2,
	ZT_MAC_CIPHER_WEP104        = 3,
	ZT_MAC_CIPHER_WPI_SM4       = 4,
	ZT_MAC_CIPHER_BIP_CMAC_128  = 5,
	ZT_MAC_CIPHER_MAX_NUM       = 6
};

enum ZT_PS_MODE_STATE {
	ZT_PS_MODE_OFF              = 0,
	ZT_PS_MODE_ON               = 1,
	ZT_PS_MODE_ON_DYN           = 2,
	ZT_PS_MODE_MAX_NUM
};

enum mac_ac
{
    /// Background
    AC_BK = 0,
    /// Best-effort
    AC_BE,
    /// Video
    AC_VI,
    /// Voice
    AC_VO,
    /// Number of access categories
    AC_MAX
};

/* protocol data struct define */
#pragma pack(1)
struct mm_version_cfm
{
    /// Version of the LMAC FW
    uint32_t version_lmac;
    /// Version1 of the MAC HW (as encoded in version1Reg MAC HW register)
    uint32_t version_machw_1;
    /// Version2 of the MAC HW (as encoded in version2Reg MAC HW register)
    uint32_t version_machw_2;
    /// Version1 of the PHY (depends on actual PHY)
    uint32_t version_phy_1;
    /// Version2 of the PHY (depends on actual PHY)
    uint32_t version_phy_2;
    /// Supported Features
    uint32_t features;
    /// Maximum number of supported stations
    uint16_t max_sta_nb;
    /// Maximum number of supported virtual interfaces
    uint8_t max_vif_nb;
};

struct version_info {
	uint16_t protocol_version;
	uint32_t lmac_version;
	uint32_t mac_hw_version1;
	uint32_t mac_hw_version2;
	uint32_t phy_version1;
	uint32_t phy_version2;
};

struct buffer_info {
	uint32_t tx_buffer_size;
	uint32_t rx_buffer_size;
};

struct vif_add_info {
	uint8_t type;
	uint8_t mac_addr[6];
	uint8_t p2p;
};

#define  ZTOP_IEEE80211_NUM_TIDS			16
struct ztop_ieee80211_sta_aggregates {
	uint16_t max_amsdu_len;

	uint16_t max_rc_amsdu_len;
	uint16_t max_tid_amsdu_len[ZTOP_IEEE80211_NUM_TIDS];
};

#define ZTOP_IEEE80211_HT_MCS_MASK_LEN		10
struct ztop_ieee80211_mcs_info {
	uint8_t  rx_mask[ZTOP_IEEE80211_HT_MCS_MASK_LEN];
	uint16_t rx_highest;
	uint8_t  tx_params;
	uint8_t  reserved[3];
};

struct ztop_ieee80211_sta_ht_cap {
	uint16_t cap;
	uint8_t  ht_supported;
	uint8_t  ampdu_factor;
	uint8_t  ampdu_density;
	struct ztop_ieee80211_mcs_info mcs;
};

struct ztop_ieee80211_vht_mcs_info {
	uint16_t rx_mcs_map;
	uint16_t rx_highest;
	uint16_t tx_mcs_map;
	uint16_t tx_highest;
};

struct ztop_ieee80211_sta_vht_cap {
	uint8_t vht_supported;
	uint32_t cap;
	struct ztop_ieee80211_vht_mcs_info vht_mcs;
};

struct ztop_ieee80211_he_cap_elem {
	uint8_t mac_cap_info[6];
	uint8_t phy_cap_info[11];
};

struct ztop_ieee80211_he_mcs_nss_supp {
	uint16_t rx_mcs_80;
	uint16_t tx_mcs_80;
	uint16_t rx_mcs_160;
	uint16_t tx_mcs_160;
	uint16_t rx_mcs_80p80;
	uint16_t tx_mcs_80p80;
};

#define ZTOP_IEEE80211_HE_PPE_THRES_MAX_LEN		25
struct ztop_ieee80211_sta_he_cap {
	uint8_t has_he;
	struct ztop_ieee80211_he_cap_elem he_cap_elem;
	struct ztop_ieee80211_he_mcs_nss_supp he_mcs_nss_supp;
	uint8_t ppe_thres[ZTOP_IEEE80211_HE_PPE_THRES_MAX_LEN];
};

struct sta_add_info {
	uint8_t  vif_idx;
	uint8_t  mac_addr[6];
	uint32_t paid_gid;
	uint8_t  tdls_sta;
	uint8_t  tdls_sta_initiator;
	uint8_t  tdls_chsw_allowed;
	uint8_t  bssid_index;
	uint8_t  max_bssid_ind;
	uint8_t  smps_mode;
	uint8_t  bandwidth;
	struct ztop_ieee80211_sta_aggregates agg;
	uint32_t supp_rates[4];
	struct ztop_ieee80211_sta_ht_cap ht_cap;
	struct ztop_ieee80211_sta_vht_cap vht_cap;
	struct ztop_ieee80211_sta_he_cap he_cap;
};

struct sta_add_ans {
	uint8_t  sta_idx;
	uint8_t  hw_sta_idx;
};

struct edca_info {
	uint8_t  vif_idx;
	uint8_t  hw_queue;
	uint8_t  uapsd;
	uint32_t ac_param;
};

struct channel_info {
	uint8_t  band;
	uint8_t  type;
	uint16_t prim20_freq;
	uint16_t center1_freq;
	uint16_t center2_freq;
	uint16_t flags;
	int8_t	 tx_power;
	uint8_t  index;
};

struct channel_info_ans {
	uint8_t radio_idx;
	int8_t  power;
};

struct key_info {
	uint8_t  vif_idx;
	uint8_t  sta_idx;
	uint8_t  key_idx;
	uint8_t  key_len;
	uint8_t  key_data[32];
	uint8_t  cipher_suite;
	uint8_t  spp;
	uint8_t  pairwise;
};

struct ba_info {
	uint8_t sta_idx;
	uint8_t type;
	uint8_t tid;
	uint8_t bufsz;
	uint16_t ssn;
};

struct power_info_ans {
	uint8_t radio_idx;
	int8_t  power;
};

struct sta_rc_update_info {
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t bw;
	uint8_t nss;
};

struct rx_per_stat {
	uint32_t mac_rx_ok_count;
	uint32_t rx_per;
};

struct rx_per_set_req {
	uint32_t rx_pkt_total_cnt;
};

struct rx_per_set_cfm {
	uint8_t status;
	uint32_t mac_rx_ok_count;
	uint32_t rx_per;
};

struct start_req {
    /// UAPSD timeout
    uint32_t uapsd_timeout;
    /// Local LP clock accuracy (in ppm)
    uint16_t tx_timeout[AC_MAX];

    struct ztop_ini_data ini_file;
};

#pragma pack()


struct rf_cal_info_req {
#define CAL_PARAM_MAX_NUM    16
	uint8_t cal_type;
	uint8_t cmd_idx;
	uint32_t params[CAL_PARAM_MAX_NUM];
};
struct rf_cal_info_cfm {
	uint8_t status;
};

struct str_part {
	char* str;
	int   str_len;
};

struct str_struct {
	int params_cnt;         /* indicate the number of params to deal with */
	int cur_para_idx;       /* point to the start param to deal with */
	struct str_part params[USER_MAX_PARAM_CNT];
};

/* function declare */
void zt_msg_error_handler(uint8_t result);
int zt_msg_sys_reset(struct hif_node_st *hif_node);
int zt_msg_sys_start(struct hif_node_st *hif_node, uint32_t uapsd_timeout);
int zt_msg_sys_set_idle(struct hif_node_st *hif_node, uint8_t hw_idle);
int zt_msg_version_get(struct hif_node_st *hif_node, struct version_info *version);
int zt_msg_buffer_info_get(struct hif_node_st *hif_node, struct buffer_info *buffer_info);
int zt_msg_efuse_mac_addr_get(struct hif_node_st *hif_node, uint8_t *mac_addr);
int zt_msg_if_add(struct hif_node_st *hif_node, struct vif_add_info *vif_info, uint8_t *vif_idx);
int zt_msg_sta_add(struct hif_node_st *hif_node, struct sta_add_info *sta_add_info, struct sta_add_ans *sta_add_ans);
int zt_msg_sta_del(struct hif_node_st *hif_node, uint8_t sta_idx);
int zt_msg_if_remove(struct hif_node_st *hif_node, uint8_t vif_idx);
int zt_msg_edca_set(struct hif_node_st *hif_node, struct edca_info *edca_info);
int zt_msg_channel_set(struct hif_node_st *hif_node, struct channel_info *channel_info, struct channel_info_ans *info_ans);
int zt_msg_scan_ctrl(struct hif_node_st *hif_node, uint8_t mode);
int zt_msg_dtim_set(struct hif_node_st *hif_node, uint8_t dtim_period);
int zt_msg_beacon_int_set(struct hif_node_st *hif_node, uint8_t vif_index,  uint16_t beacon_int);
int zt_msg_vif_state_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t active, uint16_t aid);
int zt_msg_bssid_set(struct hif_node_st *hif_node, uint8_t vif_index, const uint8_t *bssid);
int zt_msg_basic_rate_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t band, uint32_t rates);
int zt_msg_slottime_set(struct hif_node_st *hif_node, int use_short_slot);
int zt_msg_key_add(struct hif_node_st *hif_node, struct key_info *key_info, uint8_t *hw_key_idx);
int zt_msg_key_del(struct hif_node_st *hif_node, uint8_t hw_key_idx);
int zt_msg_ba_add(struct hif_node_st *hif_node, struct ba_info *ba_info);
int zt_msg_ba_del(struct hif_node_st *hif_node, uint8_t sta_idx, uint8_t tid);
int zt_msg_power_set(struct hif_node_st *hif_node, uint8_t vif_index, int8_t power, struct power_info_ans *info_ans);
int zt_msg_ps_mode_set(struct hif_node_st *hif_node, uint8_t ps_mode);
int zt_msg_ps_options_set(struct hif_node_st *hif_node, uint8_t vif_index, uint16_t listen_interval, uint8_t dont_listen_bc_mc);
int zt_msg_tim_update(struct hif_node_st *hif_node, uint8_t vif_index, uint16_t aid, uint8_t tx_avail);
int zt_msg_rssi_thold_cfg(struct hif_node_st *hif_node, uint8_t vif_index, int8_t rssi_thold, uint8_t rssi_hyst);
int zt_msg_sta_rc_update(struct hif_node_st *hif_node, struct sta_rc_update_info *sta_rc_update);
int zt_msg_bss_color_set(struct hif_node_st *hif_node, uint8_t vif_index, uint8_t bss_color, uint8_t enabled, uint8_t partial);
int zt_msg_tx_empty_get(struct hif_node_st *hif_node, uint8_t *state);


#endif  /* __ZT_CORE_MSG_H__ */

