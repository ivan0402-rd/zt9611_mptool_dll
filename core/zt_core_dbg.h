/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * debug communication
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT_CORE_DBG_H__
#define __ZT_CORE_DBG_H__

#define ztop_memcpy                  memcpy
#define ztop_memcmp                  memcmp
#define ztop_memset                  memset
#define ztop_strcmp				   strcmp

#if 0 //9612
enum ZT_CORE_DBG_CMD {
	ZT_CORE_DBG_MP_MODE = 1024 + 0,
	ZT_CORE_DBG_TX_START = 1024 + 2,
	ZT_CORE_DBG_TX_STOP = 1024 + 4,
	ZT_CORE_DBG_RX_START = 1024 + 6,
	ZT_CORE_DBG_RX_STOP = 1024 + 8,
	ZT_CORE_DBG_TRX_STAT_GET = 1024 + 10,
	ZT_CORE_DBG_TRX_STAT_RESET = 1024 + 12,
	ZT_CORE_DBG_TRX_CTRL = 1024 + 14,
	ZT_CORE_DBG_XTAL_FREQ_CAL_SET = 1024 + 16,
	ZT_CORE_DBG_XTAL_FREQ_CAL_GET = 1024 + 18,
	ZT_CORE_DBG_TEMPERATUTE_GET = 1024 + 20,
	ZT_CORE_DBG_RX_ANT_SET = 1024 + 22,
	ZT_CORE_DBG_USB_U3_ENUM_SET = 1024 + 24,
	ZT_CORE_DBG_SAMPLE_SET = 1024 + 26,
	ZT_CORE_DBG_RX_GAIN_FIX = 1024 + 28,
	ZT_CORE_DBG_TSENSOR_SET = 1024 + 30,
	ZT_CORE_DBG_INI_SET = 1024 + 32,
	ZT_CORE_DBG_RX_PER_SET = 1024 + 34,

	ZT_CORE_DBG_WIFI_REG_READ = 1024 + 64,
	ZT_CORE_DBG_WIFI_REG_WRITE = 1024 + 66,
	ZT_CORE_DBG_RF_REG_READ = 1024 + 68,
	ZT_CORE_DBG_RF_REG_WRITE = 1024 + 70,
	ZT_CORE_DBG_WIFI_MEM_READ = 1024 + 72,
	ZT_CORE_DBG_WIFI_MEM_WRITE = 1024 + 74,
	ZT_CORE_DBG_NO_RESP_MSG = 1024 + 126, // noneed FW handle

	ZT_CORE_DBG_EFUSR_FREE_PHYSPACE_GET = 1024 + 128,
	ZT_CORE_DBG_EFUSE_LOGIC_READ = 1024 + 130,
	ZT_CORE_DBG_EFUSE_LOGIC_WRITE = 1024 + 132,
	ZT_CORE_DBG_EFUSE_PHYSICAL_READ = 1024 + 134,
	ZT_CORE_DBG_EFUSE_PHYSICAL_WRITE = 1024 + 136,
	ZT_CORE_DBG_EFUSE_GET = 1024 + 138,
	ZT_CORE_DBG_EFUSE_SET = 1024 + 140,

	ZT_CORE_DBG_RF_CTRL_MODE = 1024 + 192,
	ZT_CORE_DBG_RF_GAIN_SET = 1024 + 194,
	ZT_CORE_DBG_RF_SINGLE_TONE_GEN = 1024 + 196,
	ZT_CORE_DBG_RF_TONE_DECT_PARAM = 1024 + 198,
	ZT_CORE_DBG_RF_TONE_DECT_POS = 1024 + 200,
	ZT_CORE_DBG_RF_TONE_IPC = 1024 + 202,
	ZT_CORE_DBG_RF_CAL = 1024 + 204,

	ZT_CORE_DBG_RRM_RATE_INFO_CFG = 1024 + 256,
	ZT_CORE_DBG_RRM_FEC_CODING_CFG = 1024 + 258,
	ZT_CORE_DBG_RRM_NTX_ANTANSET_CFG = 1024 + 260,
	ZT_CORE_DBG_RRM_TPC_CODE_CFG = 1024 + 262,
	ZT_CORE_DBG_RRM_PROT_MODE_CFG = 1024 + 264,
	ZT_CORE_DBG_RRM_DEBUG_LEVEL_CFG = 1024 + 266,
	ZT_CORE_DBG_RRM_STBC_CFG = 1024 + 268,
	ZT_CORE_DBG_RRM_EDCA_CFG = 1024 + 270,

	ZT_CORE_DBG_TRX_TEST = 1024 + 300,
	ZT_CORE_DBG_MACBYP_TX_TEST = 1024 + 302,

	ZT_CORE_DBG_LOG_LEVEL_GET = 1024 + 384,
	ZT_CORE_DBG_LOG_LEVEL_SET = 1024 + 386,
	ZT_CORE_DBG_LOG_STATIS_GET = 1024 + 388,

	/* device dbg IND msg */
	ZT_CORE_DBG_IND_START = 1024 + 512,
	ZT_CORE_IND_FW_ASSERT = ZT_CORE_DBG_IND_START,
	ZT_CORE_IND_RRM_STAT_UPDATE = 1024 + 513,
};
#else	//9611
enum ZT_CORE_DBG_CMD {
	ZT_CORE_DBG_MP_MODE = 1024 + 0,
	ZT_CORE_DBG_TX_START = 1024 + 2,
	ZT_CORE_DBG_TX_STOP = 1024 + 4,
	ZT_CORE_DBG_RX_START = 1024 + 6,
	ZT_CORE_DBG_RX_STOP = 1024 + 8,
	ZT_CORE_DBG_TRX_STAT_GET = 1024 + 72,
	ZT_CORE_DBG_TRX_STAT_RESET = 1024 + 74,
	ZT_CORE_DBG_TRX_CTRL = 1024 + 14,
	ZT_CORE_DBG_XTAL_FREQ_CAL_SET = 1024 + 16,
	ZT_CORE_DBG_XTAL_FREQ_CAL_GET = 1024 + 18,
	ZT_CORE_DBG_TEMPERATUTE_GET = 1024 + 80,
	ZT_CORE_DBG_RX_ANT_SET = 1024 + 22,
	ZT_CORE_DBG_USB_U3_ENUM_SET = 1024 + 24,
	ZT_CORE_DBG_SAMPLE_SET = 1024 + 26,
	ZT_CORE_DBG_RX_GAIN_FIX = 1024 + 28,
	ZT_CORE_DBG_TSENSOR_SET = 1024 + 30,
	ZT_CORE_DBG_INI_SET = 1024 + 32,
	ZT_CORE_DBG_RX_PER_SET = 1024 + 76,

	ZT_CORE_DBG_WIFI_REG_READ = 1024 + 64,
	ZT_CORE_DBG_WIFI_REG_WRITE = 1024 + 66,
	ZT_CORE_DBG_RF_REG_READ = 1024 + 68,
	ZT_CORE_DBG_RF_REG_WRITE = 1024 + 70,
	ZT_CORE_DBG_WIFI_MEM_READ = 1024 + 72,
	ZT_CORE_DBG_WIFI_MEM_WRITE = 1024 + 74,
	ZT_CORE_DBG_NO_RESP_MSG = 1024 + 126, // noneed FW handle

	ZT_CORE_DBG_EFUSR_FREE_PHYSPACE_GET = 1024 + 128,
	ZT_CORE_DBG_EFUSE_LOGIC_READ = 1024 + 130,
	ZT_CORE_DBG_EFUSE_LOGIC_WRITE = 1024 + 132,
	ZT_CORE_DBG_EFUSE_PHYSICAL_READ = 1024 + 134,
	ZT_CORE_DBG_EFUSE_PHYSICAL_WRITE = 1024 + 136,
	ZT_CORE_DBG_EFUSE_GET = 1024 + 138,
	ZT_CORE_DBG_EFUSE_SET = 1024 + 140,

	ZT_CORE_DBG_RF_CTRL_MODE = 1024 + 192,
	ZT_CORE_DBG_RF_GAIN_SET = 1024 + 194,
	ZT_CORE_DBG_RF_SINGLE_TONE_GEN = 1024 + 196,
	ZT_CORE_DBG_RF_TONE_DECT_PARAM = 1024 + 198,
	ZT_CORE_DBG_RF_TONE_DECT_POS = 1024 + 200,
	ZT_CORE_DBG_RF_TONE_IPC = 1024 + 202,
	ZT_CORE_DBG_RF_CAL = 1024 + 204,

	ZT_CORE_DBG_RRM_RATE_INFO_CFG = 1024 + 11,
	ZT_CORE_DBG_RRM_FEC_CODING_CFG = 1024 + 13,
	ZT_CORE_DBG_RRM_NTX_ANTANSET_CFG = 1024 + 21,
	ZT_CORE_DBG_RRM_TPC_CODE_CFG = 1024 + 17,
	ZT_CORE_DBG_RRM_PROT_MODE_CFG = 1024 + 19,
	ZT_CORE_DBG_RRM_DEBUG_LEVEL_CFG = 1024 + 23,
	ZT_CORE_DBG_RRM_STBC_CFG = 1024 + 15,
	ZT_CORE_DBG_RRM_EDCA_CFG = 1024 + 27,

	ZT_CORE_DBG_TRX_TEST = 1024 + 36,
	ZT_CORE_DBG_MACBYP_TX_TEST = 1024 + 38,

	ZT_CORE_DBG_LOG_LEVEL_GET = 1024 + 384,
	ZT_CORE_DBG_LOG_LEVEL_SET = 1024 + 386,
	ZT_CORE_DBG_LOG_STATIS_GET = 1024 + 388,

	/* device dbg IND msg */
	ZT_CORE_DBG_IND_START = 1024 + 512,
	ZT_CORE_IND_FW_ASSERT = ZT_CORE_DBG_IND_START,
	ZT_CORE_IND_RRM_STAT_UPDATE = 1024 + 513,
}; 
#endif 


enum ZT_CORE_DBG_EFUSE_CODE {
	ZT_CORE_DBG_EFUSE_CODE_MAC           = 0x00,
	ZT_CORE_DBG_EFUSE_CODE_VID           = 0x01,
	ZT_CORE_DBG_EFUSE_CODE_PID           = 0x02,
	ZT_CORE_DBG_EFUSE_CODE_MANUFACTURE   = 0x03,
	ZT_CORE_DBG_EFUSE_CODE_PRODUCT       = 0x04,
	ZT_CORE_DBG_EFUSE_CODE_FREQ_CAL      = 0x05,
	ZT_CORE_DBG_EFUSE_CODE_TEMP_CAL      = 0x06,
	ZT_CORE_DBG_EFUSE_CODE_THERMAL       = 0x07,
	ZT_CORE_DBG_EFUSE_CODE_CHANNEL_PLAN  = 0x08,
	ZT_CORE_DBG_EFUSE_CODE_POWER_CAL     = 0x09,
	ZT_CORE_DBG_EFUSE_CODE_VCM           = 0x0A,
};

enum ZT_DBG_TX_START_MODE {
	ZT_TX_START_CARRY_MODE                  = 0,
	ZT_TX_START_SINGLE_MODE                 = 1,
	ZT_TX_START_FW_MODE                     = 2
};

enum ZT_DBG_RATE_MODE {
	ZT_RATE_MODE_FIXED                      = 0,
	ZT_RATE_MODE_AUTO                       = 1,
};

enum ZT_DBG_PACKET_TYPE {
	ZT_PKT_TYPE_UCAST_DATA                  = 0,
	ZT_PKT_TYPE_MCAST_DATA                  = 1,
	ZT_PKT_TYPE_UCAST_MGMT                  = 2,
	ZT_PKT_TYPE_MCAST_MGMT                  = 3,
	ZT_PKT_TYPE_CTRL                        = 4,
	ZT_PKT_TYPE_RTS_CTS                     = 5,
	ZT_PKT_TYPE_NUM                         = 6
};

enum ZT_DBG_FORMAT_MOD {
	ZT_FORMAT_MOD_NON_HT                    = 0,
	ZT_FORMAT_MOD_DUP_OFDM                  = 1,
	ZT_FORMAT_MOD_HT_MF                     = 2,
	ZT_FORMAT_MOD_HT_GF                     = 3,
	ZT_FORMAT_MOD_VHT                       = 4,
	ZT_FORMAT_MOD_HE_SU                     = 5,
	ZT_FORMAT_MOD_HE_MU                     = 6,
	ZT_FORMAT_MOD_HE_ER                     = 7,
};

/* phy mode 11a/b/g/n/ac/ax/er */
enum format {
	RRM_FORMATMOD_NON_HT,
	RRM_FORMATMOD_NON_HT_DUP_OFDM,
	RRM_FORMATMOD_HT_MF,
	RRM_FORMATMOD_HT_GF,
	RRM_FORMATMOD_VHT,
	RRM_FORMATMOD_HE_SU,
	RRM_FORMATMOD_HE_MU,
	RRM_FORMATMOD_HE_ER,
	RRM_FORMATMOD_MAX,
};

/* phy bandwith */
enum bandwith {
	RRM_PHY_BW_20,
	RRM_PHY_BW_40,
	RRM_PHY_BW_106TONE = RRM_PHY_BW_40,
	RRM_PHY_BW_80,
	RRM_PHY_BW_MAX,
};

/* GI */
enum pre_type {
	RRM_PRE_TYPE_SHORT,
	RRM_PRE_TYPE_LONG,
	RRM_PRE_TYPE_MAX,
};

enum gi_type {
	RRM_GI_LONG,
	RRM_GI_SHORT,
	RRM_GI_0_8 = RRM_GI_LONG,
	RRM_GI_1_6,
	RRM_GI_3_2,
	RRM_GI_MAX,
};

/* ltf */
enum ltf_type {
	RRM_HE_LTF_3_2,
	RRM_HE_LTF_6_4,
	RRM_HE_LTF_12_8,
	RRM_HE_LTF_MAX,
};

/* for rrm pkt_type */
enum pkt_type {
	RRM_PKT_TYPE_UCAST_DATA,
	RRM_PKT_TYPE_BCAST_DATA,
	RRM_PKT_TYPE_UCAST_MGMT,
	RRM_PKT_TYPE_BCAST_MGMT,
	RRM_PKT_TYPE_CTRL_PKT,
	RRM_PKT_TYPE_PROT_PKT,
	RRM_PKT_TYPE_MAX,
};

enum rate_mcs {
	RRM_HW_RATE_MCS_0,
	RRM_HW_RATE_1MBPS = RRM_HW_RATE_MCS_0,
	RRM_HW_RATE_MCS_1,
	RRM_HW_RATE_2MBPS = RRM_HW_RATE_MCS_1,
	RRM_HW_RATE_MCS_2,
	RRM_HW_RATE_5_5MBPS = RRM_HW_RATE_MCS_2,
	RRM_HW_RATE_MCS_3,
	RRM_HW_RATE_11MBPS = RRM_HW_RATE_MCS_3,
	RRM_HW_RATE_MCS_4,
	RRM_HW_RATE_6MBPS = RRM_HW_RATE_MCS_4,
	RRM_HW_RATE_MCS_5,
	RRM_HW_RATE_9MBPS = RRM_HW_RATE_MCS_5,
	RRM_HW_RATE_MCS_6,
	RRM_HW_RATE_12MBPS = RRM_HW_RATE_MCS_6,
	RRM_HW_RATE_MCS_7,
	RRM_HW_RATE_18MBPS = RRM_HW_RATE_MCS_7,
	RRM_HW_RATE_MCS_8,
	RRM_HW_RATE_24MBPS = RRM_HW_RATE_MCS_8,
	RRM_HW_RATE_MCS_9,
	RRM_HW_RATE_36MBPS = RRM_HW_RATE_MCS_9,
	RRM_HW_RATE_MCS_10,
	RRM_HW_RATE_48MBPS = RRM_HW_RATE_MCS_10,
	RRM_HW_RATE_MCS_11,
	RRM_HW_RATE_54MBPS = RRM_HW_RATE_MCS_11,
	RRM_HW_RATE_MCS_12,
	RRM_HW_RATE_MCS_13,
	RRM_HW_RATE_MCS_14,
	RRM_HW_RATE_MCS_15,
	RRM_HW_RATE_MCS_32 = 32,
	RRM_HW_RATE_MAX
};

/* nss */
enum nss_type {
	RRM_NSS_1,
	RRM_NSS_2,
	RRM_NSS_MAX,
};
enum fixed_type {
	RRM_CFG_FIXED_TYPE,
	RRM_CFG_AUTO_TYPE,
};

enum rrm_bool {
	RRM_BOOL_FALSE,
	RRM_BOOL_TRUE,
};

enum prot_mode_type {
	RRM_PROT_MODE_NON,
	RRM_PROT_MODE_SELF_CTS,     /* cfg self_cts */
	RRM_PROT_MODE_RTS_CTS,      /* cfg rts_cts  */
	RRM_PROT_MODE_MAX,
};





/* protocol data struct define */
#pragma pack(1)

#define ZTOP_RX_STAT_GAP (HZ)
#define ZTOP_RX_MPDU_LEN (9)   /* 0~1000;1000~2000;...;8000~9000 */
#define ZTOP_RX_RATE_RANK (6)

struct fw_tx_info {
	uint32_t tx_cnt;
	uint16_t length;
	uint8_t  agg;
	uint16_t mpdu_cnt;
	uint16_t tx_delay;
};

//struct trx_stat {
//	uint32_t mac_tx_count;
//	uint32_t phy_tx_count;
//	uint32_t mac_rx_ok_count;
//	uint32_t mac_rx_err_count;
//	uint32_t phy_rx_ok_count;
//	uint32_t phy_rx_err_count;
//};

struct rf_single_tone_info {
	uint8_t tone_idx;
	uint16_t amp;
	uint16_t freq;
};

struct rf_detect_tone_pos {
	uint8_t rf_ch_idx;
	uint8_t tone_idx;
	uint8_t path_type;
	uint8_t det_pos;
};

struct rf_detect_tone_value {
	uint32_t acc_i;
	uint32_t acc_q;
};

struct rf_cali_info {
#define CALI_PARAM_NUM    10
	uint8_t cali_type;
	uint8_t cmd_idx;
	uint32_t params[CALI_PARAM_NUM];
};

struct leagcy_rate_cfg {
	uint8_t rate;
	uint8_t bw;
	uint8_t preamble_type;
};

struct ht_rate_cfg {
	uint8_t mcs;
	uint8_t bw;
	uint8_t gi;
};

struct vht_rate_cfg {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
};

struct  he_su_rate_cfg {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
	uint8_t ltf;
	uint8_t dcm;
};

struct  he_er_rate_cfg {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
	uint8_t ltf;
	uint8_t dcm;
};

union wifi_rate_info {
	struct leagcy_rate_cfg   leagcy_rate;
	struct ht_rate_cfg       ht_rate;
	struct vht_rate_cfg      vht_rate;
	struct he_su_rate_cfg    he_su_rate;
	struct he_er_rate_cfg    he_er_rate;
};

struct rate_info_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint8_t format_mod;

	union wifi_rate_info rate_info;
};

struct rrm_common_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t all_user;
	uint8_t pkt_type;
	uint8_t fixed_auto;
};

struct fec_coding_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint8_t fec_coding;
};

struct ntx_antanset_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint8_t ntx;
	uint8_t antanset;
};

struct tpc_code_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint8_t tpc_idx;
};

struct prot_mode_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint8_t prot_mode;
};

struct rrm_debug_cfg {
	uint8_t band;
	uint8_t vif_idx;
	uint8_t sta_idx;
	uint8_t alluser;
	uint8_t pkt_type;
	uint8_t fixed_auto;
	uint16_t debug_info;
};

struct zt_trace_statis {
	uint32_t cur_trace_sn;
	uint32_t cur_trace_lost_nums;
};

struct always_cfg {
	uint8_t down_up;
	union {
		struct tx_always {
			uint8_t on;
			uint8_t is_agg;
			uint16_t frame_len;
			uint32_t frame_cnt;
			uint16_t tx_delay;
			uint8_t mpdu_cnt;
			uint8_t data_type;
		} tx;
		struct rx_always {
			uint8_t on;
			uint8_t mac[6];
		}rx;
	};
};

struct rrm_stbc_cfg {
	struct rrm_common_cfg cfg;
	uint8_t enable;                  /* disable:0; enable:1 */
};

struct legacy_rate {
	uint8_t mcs;
	uint8_t bw;
	uint8_t pre_type;
};

struct ht_rate {
	uint8_t mcs;
	uint8_t bw;
	uint8_t gi;
};

struct vht_rate {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
};

struct he_rate {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
	uint8_t ltf;
	uint8_t dcm;
};

union rate_cfg {
	struct legacy_rate legacy;  /* non_ht; non_ht_ofdm_dup; */
	struct ht_rate ht;          /* 11n */
	struct vht_rate vht;        /* 11ac */
	struct he_rate he;          /* 11ac/11ac_er */
};

struct rrm_cfg_rate_info {
	struct rrm_common_cfg cfg;
	uint8_t format_mode;
	union rate_cfg rate_info;
};

struct macbyp_tx_param {
	uint8_t band;
	uint8_t tx_en;

	uint8_t format_mode;
	uint8_t mcs;
	uint8_t bw;
	uint8_t pre_type;
	uint8_t nss;
	uint8_t gi;
	uint8_t ltf;
	uint8_t dcm;
	uint8_t ant_set;
	uint8_t fec_coding;              /* bcc:0; ldpc:1 */
	uint8_t tpc_code;
	uint16_t center_freq;
	uint32_t frame_len;
	uint32_t interframe_delay;
};

struct param_cmd {
	char* name;
	uint8_t value;
};

struct ctrl_set_req {
	uint8_t mode;
};

struct ctrl_set_cfm {
	uint8_t status;
};

#pragma pack()

struct trx_stat {
	uint32_t mac_tx_count;
	uint32_t phy_tx_count;
	uint32_t mac_rx_ok_count;
	uint32_t mac_rx_err_count;
	uint32_t phy_rx_ok_count;
	uint32_t phy_rx_err_count;
};

union rate_stat_info {
	uint32_t rate_data;
	struct {
		uint32_t format : 3;
		uint32_t bw : 3;
		uint32_t gi : 2;
		uint32_t nss : 2;
		uint32_t mcs : 7;
		uint32_t rsv : 15;
	} s;
};
struct rx_stat {
	/* statistics */
	uint32_t rx_mpdu_cnt;                 /* rx_mpdu_cnt must be the first statistics item */
	uint32_t rx_mpdu_cnt_last;
	uint32_t rx_mpdu_cnt_last_max;
	uint32_t rx_mpdu_len[ZTOP_RX_MPDU_LEN];
	union rate_stat_info rx_rate[ZTOP_RX_RATE_RANK];  /* rx_rate --- rx_rate_cnt */
	uint32_t rx_rate_cnt[ZTOP_RX_RATE_RANK];
	uint8_t rssi;        /* just record the latest */
};



/* function declare */
int zt_dbg_mp_mode_ctrl(struct hif_node_st *hif_node, uint8_t mode);
int zt_dbg_tx_start(struct hif_node_st *hif_node, uint8_t mode, struct fw_tx_info *fw_tx_info);
int zt_dbg_tx_stop(struct hif_node_st *hif_node, uint8_t mode);
int zt_dbg_rx_start(struct hif_node_st *hif_node, uint8_t mode, uint8_t *mac);
int zt_dbg_rx_stop(struct hif_node_st *hif_node, uint8_t mode);
int zt_dbg_trx_stat_get(struct hif_node_st *hif_node, struct trx_stat *trx_stat);
int zt_dbg_trx_stat_reset(struct hif_node_st *hif_node);
int zt_dbg_trx_ctrl(struct hif_node_st *hif_node, uint8_t rf_ch, uint8_t mode, uint8_t state);
int zt_dbg_xtal_freq_cal_set(struct hif_node_st *hif_node, uint16_t value);
int zt_dbg_xtal_freq_cal_get(struct hif_node_st *hif_node, uint16_t *pvalue);
int zt_dbg_temperature_get(struct hif_node_st *hif_node, uint16_t *pvalue);
//int zt_dbg_wifi_reg_read(struct hif_node_st *hif_node, uint32_t addr, uint8_t *buffer, uint32_t len);
//int zt_dbg_wifi_reg_write(struct hif_node_st *hif_node, uint32_t addr, uint8_t *buffer, uint32_t len);
int zt_dbg_phy_reg_read(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_phy_reg_write(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_wifi_mem_read(struct hif_node_st *hif_node, uint32_t addr, uint8_t *buffer, uint32_t len);
int zt_dbg_wifi_mem_write(struct hif_node_st *hif_node, uint32_t addr, uint8_t *buffer, uint32_t len);
int zt_dbg_efuse_free_physpace_get(struct hif_node_st *hif_node, uint16_t *size);
int zt_dbg_efuse_logic_read(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_efuse_logic_write(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_efuse_physical_read(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_efuse_physical_write(struct hif_node_st *hif_node, uint16_t addr, uint8_t *buffer, uint16_t len);
int zt_dbg_efuse_get(struct hif_node_st *hif_node, uint8_t sub_cmd, uint8_t *buffer, uint16_t len);
int zt_dbg_efuse_set(struct hif_node_st *hif_node, uint8_t sub_cmd, uint8_t *buffer, uint16_t len);
int zt_dbg_rf_ctrl_mode_set(struct hif_node_st *hif_node, uint8_t mode);
int zt_dbg_rf_gain_set(struct hif_node_st *hif_node, uint8_t band, uint8_t gain_type, uint8_t rf_ch_idx, int8_t gain_value, uint8_t ctrl_type);
int zt_dbg_rf_single_tone_gen(struct hif_node_st *hif_node, struct rf_single_tone_info *single_tone);
int zt_dbg_rf_tone_detect_param_set(struct hif_node_st *hif_node, uint8_t tone_idx, uint16_t detect_freq);
int zt_dbg_rf_tone_detect_value_get(struct hif_node_st *hif_node, struct rf_detect_tone_pos *detect_pos, struct rf_detect_tone_value *detect_value);
int zt_dbg_rf_tone_tpc_config(struct hif_node_st *hif_node, int8_t power);
int zt_dbg_rf_cali(struct hif_node_st *hif_node, struct rf_cali_info *cali_info);
int zt_dbg_rate_info_config(struct hif_node_st *hif_node, struct rate_info_cfg *rate_info_cfg);
int zt_dbg_fec_coding_config(struct hif_node_st *hif_node, struct fec_coding_cfg *fec_coding_cfg);
int zt_dbg_ntx_antanset_config(struct hif_node_st *hif_node, struct ntx_antanset_cfg *ntx_antanset_cfg);
int zt_dbg_tpc_code_config(struct hif_node_st *hif_node, struct tpc_code_cfg *tpc_code_cfg);
int zt_dbg_prot_mode_config(struct hif_node_st *hif_node, struct prot_mode_cfg *prot_mode_cfg);
int zt_dbg_rrm_debug_config(struct hif_node_st *hif_node, struct rrm_debug_cfg *rrm_debug_cfg);
int zt_dbg_tracelog_level_get(struct hif_node_st *hif_node, uint16_t compo_id, uint32_t *plevel);
int zt_dbg_tracelog_level_set(struct hif_node_st *hif_node, uint16_t compo_id, uint32_t level);
int zt_dbg_tracelog_statis_get(struct hif_node_st *hif_node, struct zt_trace_statis *trace_statis);

int zt_dbg_always_test_config(struct hif_node_st* hif_node, struct always_cfg* always_cfg);


int zt_dbg_ctrl_tsensor_handle(struct hif_node_st* hif_node, uint8_t enable);

int ztop_msg_rx_per_set(struct hif_node_st* hif_node, uint32_t rx_pkt_total_cnt, struct rx_per_stat* per_stat);

int ztop_msg_rf_cal(struct hif_node_st* hif_node, struct rf_cal_info_req* cal_req);


int ztop_msg_trx_stat_get(struct hif_node_st* hif_node, struct trx_stat* trx_stat);
int ztop_msg_trx_stat_reset(struct hif_node_st* hif_node, uint8_t* val);

uint32_t ztop_rx_mpdu_cnt_get(void);
void ztop_rx_stat_clear(void);

int ztop_rrm_cfg_macbyp_tx_handle(struct str_struct* str, struct macbyp_tx_param* tx_param);

#endif  /* __ZT_CORE_DBG_H__ */
