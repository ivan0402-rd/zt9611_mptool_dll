#include <stdint.h>
#include <stdbool.h>
#include <windows.h>

#include "zt_hif.h"
#include "hif_io.h"
#include "zt_os_mem.h"
#include "zt_device.h"
#include "zt_core_msg.h"
#include "zt_core_dbg.h"
#include "ztop_mp.h"
#include "zt_log.h"

// #define ZT_MP_DLL_VERSION     "V1.1.3"
//#define ZT_MP_DLL_VERSION     "V1.1.4"  // rx_per
//#define ZT_MP_DLL_VERSION     "V1.4.0"  // ZT9611 mp tool
//#define ZT_MP_DLL_VERSION     "V1.4.1"  // support BT/BLE function
//#define ZT_MP_DLL_VERSION     "V1.4.2"  // modify efuse_set/efsue_get for new listv200 efuse content pinmux.xlsx at 12/17
//#define ZT_MP_DLL_VERSION     "V1.4.3"  // tuning timeout parameter 
#define ZT_MP_DLL_VERSION     "V1.4.4"  // add USB ASYNC WRITE function, to fix zt9611 mp api occur timeout when msg_cmd be blocked sometime  
#define simple_strtol strtol
#define scnprintf(buf, size, ...) _snprintf_s((buf), (size), _TRUNCATE, __VA_ARGS__)
#define ztop_sscanf sscanf

enum nl80211_band {
	NL80211_BAND_2GHZ,
	NL80211_BAND_5GHZ,
	NL80211_BAND_60GHZ,
	NL80211_BAND_6GHZ,
	NL80211_BAND_S1GHZ,
	NL80211_BAND_LC,

	NUM_NL80211_BANDS,
};

enum nl80211_chan_width {
	NL80211_CHAN_WIDTH_20_NOHT,
	NL80211_CHAN_WIDTH_20,
	NL80211_CHAN_WIDTH_40,
	NL80211_CHAN_WIDTH_80,
	NL80211_CHAN_WIDTH_80P80,
	NL80211_CHAN_WIDTH_160,
	NL80211_CHAN_WIDTH_5,
	NL80211_CHAN_WIDTH_10,
};

struct ieee80211_channel_info {
	uint8_t index;
	uint8_t band;
	uint8_t channel_no;
	uint16_t center_freq;
};

struct ieee80211_channel_bw {
	uint8_t  index;
	uint16_t bw_type;
	uint16_t bw;
};

int zt_isspace(int x)
{
	if ((x == ' ') || (x == '\t') || (x == '\n') || (x == '\f') || (x == '\b') || (x == '\r'))
		return 1;
	else
		return 0;
}

int zt_isdigit(int x)
{
	if ((x <= '9') && (x >= '0'))
		return 1;
	else
		return 0;
}

int zt_atoi(const char* nptr)
{
	int c;
	int total;
	int sign;

	while (zt_isspace((int)(unsigned char)*nptr))
		++nptr;

	c = (int)(unsigned char)*nptr++;
	sign = c;
	if ((c == '-') || (c == '+'))
		c = (int)(unsigned char)*nptr++;

	total = 0;

	while (zt_isdigit(c)) {
		total = 10 * total + (c - '0');
		c = (int)(unsigned char)*nptr++;
	}

	if (sign == '-')
		return -total;
	else
		return total;
}

static uint16_t zt_get_num(char* str)
{
	uint32_t value;
	if (ztop_sscanf(str, "%d", &value) != 1) {
		ztop_log_err("rrm tpc_code can not parse valid vif from input params:%s\r\n", str);
		return -1;
	}
	return value;
}


static uint8_t cal_type_parse(char* param)
{
	uint8_t i;
	static const char* const cal_type_string[] = {
		"macbyp_tx",
		"vcm",
		"txdc",
		"txiq",
		"rxdc",
		"rxiq",
		"tssi",
		"rxrc",
		"dpd"
	};

	for (i = 0; i < ARRAY_SIZE(cal_type_string); i++) {
		if (strcmp(param, cal_type_string[i]) == 0)
			return i;
	}
	return 0xff;
}

#define ZTOP_CHAN2G(_idx, _chan, _freq) {       \
	.index = _idx,                              \
	.band = NL80211_BAND_2GHZ,                  \
	.channel_no  = _chan,                       \
	.center_freq = _freq,                       \
}

#define ZTOP_CHAN5G(_idx, _chan, _freq) {       \
	.index = _idx,                              \
	.band = NL80211_BAND_5GHZ,                  \
	.channel_no  = _chan,                       \
	.center_freq = _freq,                       \
}

static struct ieee80211_channel_info __gieee80211_channel_info[] = {
	ZTOP_CHAN2G(0, 1, 2412),
	ZTOP_CHAN2G(1, 2, 2417),
	ZTOP_CHAN2G(2, 3, 2422),
	ZTOP_CHAN2G(3, 4, 2427),
	ZTOP_CHAN2G(4, 5, 2432),
	ZTOP_CHAN2G(5, 6, 2437),
	ZTOP_CHAN2G(6, 7, 2442),
	ZTOP_CHAN2G(7, 8, 2447),
	ZTOP_CHAN2G(8, 9, 2452),
	ZTOP_CHAN2G(9, 10, 2457),
	ZTOP_CHAN2G(10, 11, 2462),
	ZTOP_CHAN2G(11, 12, 2467),
	ZTOP_CHAN2G(12, 13, 2472),
	ZTOP_CHAN2G(13, 14, 2484),

	ZTOP_CHAN5G(14, 36, 5180),
	ZTOP_CHAN5G(15, 40, 5200),
	ZTOP_CHAN5G(16, 44, 5220),
	ZTOP_CHAN5G(17, 48, 5240),
	ZTOP_CHAN5G(18, 52, 5260),
	ZTOP_CHAN5G(19, 56, 5280),
	ZTOP_CHAN5G(20, 60, 5300),
	ZTOP_CHAN5G(21, 64, 5320),
	ZTOP_CHAN5G(22, 100, 5500),
	ZTOP_CHAN5G(23, 104, 5520),
	ZTOP_CHAN5G(24, 108, 5540),
	ZTOP_CHAN5G(25, 112, 5560),
	ZTOP_CHAN5G(26, 116, 5580),
	ZTOP_CHAN5G(27, 120, 5600),
	ZTOP_CHAN5G(28, 124, 5620),
	ZTOP_CHAN5G(29, 128, 5640),
	ZTOP_CHAN5G(30, 132, 5660),
	ZTOP_CHAN5G(31, 136, 5680),
	ZTOP_CHAN5G(32, 140, 5700),
	ZTOP_CHAN5G(33, 144, 5720),
	ZTOP_CHAN5G(34, 149, 5745),
	ZTOP_CHAN5G(35, 153, 5765),
	ZTOP_CHAN5G(36, 157, 5785),
	ZTOP_CHAN5G(37, 161, 5805),
	ZTOP_CHAN5G(38, 165, 5825)
};

#define ZTOP_CHAN_BW(_idx, _bw_type, _bw) {     \
	.index = _idx,                              \
	.bw_type = _bw_type,                        \
	.bw = _bw,                                  \
}

static struct ieee80211_channel_bw   __gieee80211_channel_bw[] =
{
	ZTOP_CHAN_BW(0, 0, NL80211_CHAN_WIDTH_20),   // 20MHz
	ZTOP_CHAN_BW(1, 1, NL80211_CHAN_WIDTH_40),   // 40MHz-
	ZTOP_CHAN_BW(2, 1, NL80211_CHAN_WIDTH_40),   // 40MHz+
	ZTOP_CHAN_BW(3, 2, NL80211_CHAN_WIDTH_80),    // 80MHz-
	ZTOP_CHAN_BW(4, 2, NL80211_CHAN_WIDTH_80),    // 80MHz+
	ZTOP_CHAN_BW(5, 2, NL80211_CHAN_WIDTH_80),    // 80MHz--
	ZTOP_CHAN_BW(6, 2, NL80211_CHAN_WIDTH_80)    // 80MHz++
};



ZT_DLL_EXPORT const char* zt_mp_dll_version(void)
{
	return ZT_MP_DLL_VERSION;
}

ZT_DLL_EXPORT int zt_mp_device_info_find(uint16_t vid, uint16_t pid)
{
	libusb_context* context = NULL;
	libusb_device** dev_list = NULL;
	ssize_t cnt;
	int ret = -1;

	if (libusb_init(&context) < 0) {
		ztop_log_err("libusb initialization failed");
		return -1;
	}

	cnt = libusb_get_device_list(context, &dev_list);
	if (cnt < 0) {
		ztop_log_err("Failed to get device list");
		libusb_exit(context);
		return -1;
	}

	for (ssize_t i = 0; i < cnt; i++) {
		struct libusb_device_descriptor desc;
		if (libusb_get_device_descriptor(dev_list[i], &desc) == 0) {
			if (desc.idVendor == vid && desc.idProduct == pid) {
				ztop_log_info("Found device with VID: %04X, PID: %04X", vid, pid);
				ret = 0;
				break;
			}
		}
	}

	libusb_free_device_list(dev_list, 1);
	libusb_exit(context);

	if (ret < 0) {
		ztop_log_err("Can't find the device for the vid & pid");
	}

	return ret;
}

static void* zt_mp_connect_device(struct hif_device *hif_dev)
{
    struct hif_node_st* hif_node;
    int ret;

	hif_node = zt_kzalloc(sizeof(struct hif_node_st));
	if (hif_node == NULL) {
		ztop_log_err("No memory for alloc hif_node");
		return NULL;
	}

    memcpy(&hif_node->hif_dev, hif_dev, sizeof(struct hif_device));
    hif_node->fw_dir = hif_dev->firmware;

    if (hif_node->hif_dev.pid == ZT_CHIP_PID_9611) {
        //hif_node->flags |= PRODUCT_DOWNLOAD_FW_BYPASS;
    }
    ret = zt_device_config(hif_node);
	if (ret < 0) {
		ztop_log_err("Can't config the device");
		zt_kfree(hif_node);
		return NULL;
	}

	/* sideroad msg handle info init */
	hif_node->fw_buffer = zt_kmalloc(HIF_BULK_MSG_BUF_SIZE);
	if (hif_node->fw_buffer == NULL) {
		ztop_log_err("no memmory for hif fw buffer");
		zt_kfree(hif_node);
		return NULL;
	}
	hif_node->cmd_snd_buffer = zt_kmalloc(HIF_BULK_MSG_BUF_SIZE);
	if (hif_node->cmd_snd_buffer == NULL) {
		ztop_log_err("no memmory for hif cmd buffer");
		zt_kfree(hif_node->fw_buffer);
		zt_kfree(hif_node);
		return NULL;
	}

	hif_node->cmd_rcv_buffer = zt_kmalloc(HIF_BULK_MSG_BUF_SIZE);
	if (hif_node->cmd_rcv_buffer == NULL) {
		ztop_log_err("no memmory for hif cmd buffer");
		zt_kfree(hif_node->cmd_snd_buffer);
		zt_kfree(hif_node->fw_buffer);
		zt_kfree(hif_node);
		return NULL;
	}

	//hif_node->cmd_mutex =  CreateMutex(NULL,FALSE,L"ztop_mp_dll");
	hif_node->cmd_mutex = CreateMutex(NULL, FALSE, NULL);
	hif_node->h_event_fw = CreateEvent(NULL, false, false, NULL);
	hif_node->h_event_cmd = CreateEvent(NULL, false, false, NULL);
    hif_node->ack_compelte = 0;

    ztop_log_dbg("111111\n");
    if (hif_node->ops->hif_init(hif_node) < 0) {
		zt_kfree(hif_node->cmd_rcv_buffer);
		zt_kfree(hif_node->cmd_snd_buffer);
		zt_kfree(hif_node->fw_buffer);
		zt_kfree(hif_node);
		return NULL;
	}
	ztop_log_dbg("222222\n");
    if (!(hif_node->flags & PRODUCT_DOWNLOAD_FW_BYPASS)) {
    	if (zt_hif_dev_init(hif_node) < 0) {
    		hif_node->ops->hif_exit(hif_node);
    		zt_kfree(hif_node->cmd_snd_buffer);
    		zt_kfree(hif_node->cmd_rcv_buffer);
    		zt_kfree(hif_node->fw_buffer);
    		zt_kfree(hif_node);
    		return NULL;
    	}
    }

    Sleep(50);
	ztop_log_dbg("33333333\n");
	//zt_mp_mp_ctrl((void*)hif_node, 0x01);
	return (void*)hif_node;
}

ZT_DLL_EXPORT void* zt_mp_uart_open(int com_idx, int baudrate, int bytesize, int stopbits, int parity,
                                         int fw_type, const char* firmware)
{
	struct hif_device hif_dev = { 0 };

	/* must set usb type */
	hif_dev.hif_type = HIF_UART;
	hif_dev.com_idx = com_idx;
	hif_dev.baudrate = baudrate;
	hif_dev.bytesize = bytesize;
	hif_dev.stopbits = stopbits;
	hif_dev.parity = parity;
    if (fw_type == FIRMWARE_TYPE_BT_ONLY) {
        hif_dev.firmware_type = FIRMWARE_TYPE_BT_ONLY;
    } else {
        /*  */
        hif_dev.firmware_type = FIRMWARE_TYPE_WIFI_ONLY;
    }
	hif_dev.firmware = firmware;
	return zt_mp_connect_device(&hif_dev);
}

ZT_DLL_EXPORT void* zt_mp_usb_open(uint16_t vid, uint16_t pid, const char* firmware)
{
    struct hif_device hif_dev = {0};

    /* must set usb type */
    hif_dev.hif_type = HIF_USB;
    hif_dev.vid = vid;
    hif_dev.pid = pid;
    hif_dev.firmware = firmware;
    return zt_mp_connect_device(&hif_dev);
}

static void zt_mp_disconnect_devive(void* handle)
{
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;
    if (!hif_node) {
        ztop_log_info("handle is NULL, bypass disconnect");
        return;
    }

    if (!(hif_node->flags & PRODUCT_DOWNLOAD_FW_BYPASS)) {
        zt_hif_dev_exit(hif_node);
    }
	hif_node->ops->hif_exit(hif_node);
	CloseHandle(hif_node->cmd_mutex);
	CloseHandle(hif_node->h_event_fw);
	CloseHandle(hif_node->h_event_cmd);
	zt_kfree(hif_node->cmd_snd_buffer);
	zt_kfree(hif_node->cmd_rcv_buffer);
	zt_kfree(hif_node->fw_buffer);
	zt_kfree(hif_node);
}

ZT_DLL_EXPORT void zt_mp_usb_close(void* handle)
{
	zt_mp_disconnect_devive(handle);
}

ZT_DLL_EXPORT void zt_mp_uart_close(void* handle)
{
	zt_mp_disconnect_devive(handle);
}

ZT_DLL_EXPORT int zt_mp_mp_ctrl(void* handle, uint8_t mode)
{
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	if (hif_node->hif_dev.pid == 0x9611) {
		return 0;
	}

	return zt_dbg_mp_mode_ctrl((struct hif_node_st*)handle, mode);
}

ZT_DLL_EXPORT int zt_mp_tx_start(void* handle, uint8_t mode, struct fw_tx_stat* fw_tx_stat)
{
	return zt_dbg_tx_start((struct hif_node_st*)handle, mode, (struct fw_tx_info*)fw_tx_stat);
}

ZT_DLL_EXPORT int zt_mp_tx_stop(void* handle, uint8_t mode)
{
	return zt_dbg_tx_stop((struct hif_node_st*)handle, mode);
}

ZT_DLL_EXPORT int zt_mp_rx_start(void* handle, uint8_t mode, uint8_t* mac)
{
	return zt_dbg_rx_start((struct hif_node_st*)handle, mode, mac);
}

ZT_DLL_EXPORT int zt_mp_rx_stop(void* handle, uint8_t mode)
{
	return zt_dbg_rx_stop((struct hif_node_st*)handle, mode);
}

ZT_DLL_EXPORT int zt_mp_trx_hard_stat_get(void* handle, struct trx_hw_stat* trx_hw_stat)
{
	int ret;
	struct trx_stat trx_stat;

	ret = zt_dbg_trx_stat_get((struct hif_node_st*)handle, &trx_stat);
	if (ret < 0) {
		trx_hw_stat->mac_tx_count = 0;
		trx_hw_stat->phy_tx_count = 0;
		trx_hw_stat->mac_rx_ok_count = 0;
		trx_hw_stat->mac_rx_err_count = 0;
		trx_hw_stat->phy_rx_ok_count = 0;
		trx_hw_stat->phy_rx_err_count = 0;
		return ret;
	}

	trx_hw_stat->mac_tx_count = trx_stat.mac_tx_count;
	trx_hw_stat->phy_tx_count = trx_stat.phy_tx_count;
	trx_hw_stat->mac_rx_ok_count = trx_stat.mac_rx_ok_count;
	trx_hw_stat->mac_rx_err_count = trx_stat.mac_rx_err_count;
	trx_hw_stat->phy_rx_ok_count = trx_stat.phy_rx_ok_count;
	trx_hw_stat->phy_rx_err_count = trx_stat.phy_rx_err_count;
	return 0;
}

ZT_DLL_EXPORT int zt_mp_trx_hard_stat_reset(void* handle)
{
	return zt_dbg_trx_stat_reset((struct hif_node_st*)handle);
}

ZT_DLL_EXPORT int zt_mp_trx_soft_stat_get(void* handle,
	uint32_t* tx_count, uint32_t* rx_count, uint32_t* rx_err_count)
{
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	*tx_count = hif_node->send_data_cnt;
	*rx_count = hif_node->recv_data_cnt;
	*rx_err_count = hif_node->recv_drop_cnt;
	return 0;
}

ZT_DLL_EXPORT int zt_mp_trx_soft_stat_reset(void* handle)
{
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	hif_node->send_totol_cnt = 0;
	hif_node->send_cmd_cnt = 0;
	hif_node->send_data_cnt = 0;
	hif_node->send_data_cnt = 0;
	hif_node->recv_cmd_cnt = 0;
	hif_node->recv_data_cnt = 0;
	hif_node->recv_drop_cnt = 0;
	return 0;
}

ZT_DLL_EXPORT int zt_mp_xtal_freq_cal_set(void* handle, uint16_t value)
{
	return zt_dbg_xtal_freq_cal_set((struct hif_node_st*)handle, value);
}

ZT_DLL_EXPORT int zt_mp_xtal_freq_cal_get(void* handle, uint16_t* pvalue)
{
	return zt_dbg_xtal_freq_cal_get((struct hif_node_st*)handle, pvalue);
}

ZT_DLL_EXPORT int zt_mp_temperature_get(void* handle, uint16_t* pvalue)
{
	return zt_dbg_temperature_get((struct hif_node_st*)handle, pvalue);
}

ZT_DLL_EXPORT int zt_mp_reg_read(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_wf_hw_read_reg_exp(handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_reg_write(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_wf_hw_write_reg_exp(handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_mem_read(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_dbg_wifi_mem_read((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_mem_write(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len)
{
	return zt_dbg_wifi_mem_write((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_free_physpace_get(void* handle, uint16_t* size)
{
	return zt_dbg_efuse_free_physpace_get((struct hif_node_st*)handle, size);
}

ZT_DLL_EXPORT int zt_mp_efuse_logic_read(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return zt_dbg_efuse_logic_read((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_logic_write(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return zt_dbg_efuse_logic_write((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_physical_read(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return zt_dbg_efuse_physical_read((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_physical_write(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len)
{
	return zt_dbg_efuse_physical_write((struct hif_node_st*)handle, addr, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_get(void* handle, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
	//return zt_dbg_efuse_get((struct hif_node_st*)handle, sub_cmd, buffer, len);
	return native_9611_efuse_get((struct hif_node_st*)handle, sub_cmd, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_efuse_set(void* handle, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
	//return zt_dbg_efuse_set((struct hif_node_st*)handle, sub_cmd, buffer, len);
	return native_9611_efuse_set((struct hif_node_st*)handle, sub_cmd, buffer, len);
}

ZT_DLL_EXPORT int zt_mp_leagcy_rate(void* handle, uint8_t rate, uint8_t bwIdx, uint8_t preamble_type)
{
	struct rate_info_cfg rate_cfg = { 0 };
	struct leagcy_rate_cfg* leagcy_rate = &rate_cfg.rate_info.leagcy_rate;

	uint8_t bw = __gieee80211_channel_bw[bwIdx].bw_type;

	rate_cfg.band = 0;
	rate_cfg.vif_idx = 0;
	rate_cfg.sta_idx = 255;
	rate_cfg.alluser = 0;
	rate_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	rate_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	rate_cfg.format_mod = ZT_FORMAT_MOD_NON_HT;

	leagcy_rate->rate = rate;
	leagcy_rate->bw = bw;
	leagcy_rate->preamble_type = preamble_type;
	ztop_log_info("rate_info legacy:: rate:%d bw:%d pre_type:%d", rate, bw, preamble_type);
	return zt_dbg_rate_info_config((struct hif_node_st*)handle, &rate_cfg);
}

ZT_DLL_EXPORT int zt_mp_ht_rate(void* handle, uint8_t mcs, uint8_t bwIdx, uint8_t gi)
{
	struct rate_info_cfg rate_cfg = { 0 };
	struct ht_rate_cfg* ht_rate = &rate_cfg.rate_info.ht_rate;

	uint8_t bw = __gieee80211_channel_bw[bwIdx].bw_type;

	rate_cfg.band = 0;
	rate_cfg.vif_idx = 0;
	rate_cfg.sta_idx = 255;
	rate_cfg.alluser = 0;
	rate_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	rate_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	rate_cfg.format_mod = ZT_FORMAT_MOD_HT_MF;

	ht_rate->mcs = mcs;
	ht_rate->bw = bw;
	ht_rate->gi = gi;

	ztop_log_info("rate_info HT:: mcs:%d bw:%d gi:%d", mcs, bw, gi);
	return zt_dbg_rate_info_config((struct hif_node_st*)handle, &rate_cfg);
}

ZT_DLL_EXPORT int zt_mp_vht_rate(void* handle, uint8_t mcs, uint8_t bwIdx, uint8_t nss, uint8_t gi)
{
	struct rate_info_cfg rate_cfg = { 0 };
	struct vht_rate_cfg* vht_rate = &rate_cfg.rate_info.vht_rate;

	uint8_t bw = __gieee80211_channel_bw[bwIdx].bw_type;

	rate_cfg.band = 0;
	rate_cfg.vif_idx = 0;
	rate_cfg.sta_idx = 255;
	rate_cfg.alluser = 0;
	rate_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	rate_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	rate_cfg.format_mod = ZT_FORMAT_MOD_VHT;

	vht_rate->mcs = mcs;
	vht_rate->bw = bw;
	vht_rate->nss = nss;
	vht_rate->gi = gi;

	ztop_log_info("rate_info VHT:: mcs:%d bw:%d nss:%d gi:%d", mcs, bw, nss, gi);
	return zt_dbg_rate_info_config((struct hif_node_st*)handle, &rate_cfg);
}

ZT_DLL_EXPORT int zt_mp_he_rate(void* handle, uint8_t he_mode, struct he_rate* he_rate)
{
	struct rate_info_cfg rate_cfg = { 0 };
	struct he_su_rate_cfg* he_su_rate = &rate_cfg.rate_info.he_su_rate;

	if (!((he_mode == ZT_FORMAT_MOD_HE_SU) || (he_mode == ZT_FORMAT_MOD_HE_ER))) {
		return 0;
	}

	uint8_t bw = __gieee80211_channel_bw[he_rate->bw].bw_type;

	rate_cfg.band = 0;
	rate_cfg.vif_idx = 0;
	rate_cfg.sta_idx = 255;
	rate_cfg.alluser = 0;
	rate_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	rate_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	rate_cfg.format_mod = he_mode;

	he_su_rate->mcs = he_rate->mcs;
	he_su_rate->bw = bw;
	he_su_rate->nss = he_rate->nss;
	he_su_rate->gi = he_rate->gi;
	he_su_rate->ltf = he_rate->ltf;
	he_su_rate->dcm = he_rate->dcm;

	ztop_log_info("rate_info HE:: mcs:%d bw:%d nss:%d gi:%d ltf:%d dcm:%d", he_rate->mcs, he_su_rate->bw, he_rate->nss, he_rate->gi, he_rate->ltf, he_rate->dcm);
	return zt_dbg_rate_info_config((struct hif_node_st*)handle, &rate_cfg);
}

ZT_DLL_EXPORT int zt_mp_fec_coding(void* handle, uint8_t fec_coding)
{
	struct fec_coding_cfg fec_coding_cfg = { 0 };

	fec_coding_cfg.band = 0;
	fec_coding_cfg.vif_idx = 0;
	fec_coding_cfg.sta_idx = 255;
	fec_coding_cfg.alluser = 0;
	fec_coding_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	fec_coding_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	fec_coding_cfg.fec_coding = fec_coding;

	ztop_log_info("fec_coding:: fec_coding:%d", fec_coding);
	return zt_dbg_fec_coding_config((struct hif_node_st*)handle, &fec_coding_cfg);
}

ZT_DLL_EXPORT int zt_mp_stbc_handle(void* handle, uint8_t cfg)
{
    uint8_t need_ack = 0;
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;
    struct rrm_stbc_cfg cfg_stbc = {0};
    struct rrm_common_cfg* cfg_comm = &cfg_stbc.cfg;
    uint8_t cfm;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    cfg_comm->band = 0;
    cfg_comm->vif_idx = 0;
    cfg_comm->sta_idx = 255;
    cfg_comm->all_user = 0;
    cfg_comm->pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
    cfg_comm->fixed_auto = ZT_RATE_MODE_FIXED;
    cfg_stbc.enable = cfg;

    ztop_log_info("rrm stbc:: vif_idx:%d sta_idx:%d all_user:%d pkt_type:%d fixed_auto:%d enable:%d",
                  cfg_stbc.cfg.vif_idx,
                  cfg_stbc.cfg.sta_idx,
                  cfg_stbc.cfg.all_user,
                  cfg_stbc.cfg.pkt_type,
                  cfg_stbc.cfg.fixed_auto,
                  cfg_stbc.enable);
    return zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RRM_STBC_CFG, &cfg_stbc, sizeof(cfg_stbc), &cfm, sizeof(uint8_t));
}


ZT_DLL_EXPORT int zt_mp_ntx_antanset(void* handle, uint8_t ntx, uint8_t antanset)
{
	struct ntx_antanset_cfg ntx_antanset_cfg = { 0 };

	ntx_antanset_cfg.band = 0;
	ntx_antanset_cfg.vif_idx = 0;
	ntx_antanset_cfg.sta_idx = 255;
	ntx_antanset_cfg.alluser = 0;
	ntx_antanset_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	ntx_antanset_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	ntx_antanset_cfg.ntx = ntx;
	ntx_antanset_cfg.antanset = antanset;

	ztop_log_info("ntx_antanset:: ntx:%d antanset:%d", ntx, antanset);
	return zt_dbg_ntx_antanset_config((struct hif_node_st*)handle, &ntx_antanset_cfg);
}

ZT_DLL_EXPORT int zt_mp_tpc_code(void* handle, uint8_t tpc_idx)
{
	struct tpc_code_cfg tpc_cfg = { 0 };

	tpc_cfg.band = 0;
	tpc_cfg.vif_idx = 0;
	tpc_cfg.sta_idx = 255;
	tpc_cfg.alluser = 0;
	tpc_cfg.pkt_type = ZT_PKT_TYPE_MCAST_MGMT;
	tpc_cfg.fixed_auto = ZT_RATE_MODE_FIXED;
	tpc_cfg.tpc_idx = tpc_idx;

	ztop_log_info("tpc_code:: tpc_idx:%d", tpc_idx);
	return zt_dbg_tpc_code_config((struct hif_node_st*)handle, &tpc_cfg);
}

ZT_DLL_EXPORT int zt_mp_80211_channel_set(void* handle, uint8_t chan_idx, uint8_t bw_idx)
{
	int ret = 0;
	struct channel_info channel_info;
	struct channel_info_ans channel_ans;

	if (chan_idx <= 13)
		channel_info.band = 0;
	else
		channel_info.band = 1;

	channel_info.type = __gieee80211_channel_bw[bw_idx].bw_type;

	channel_info.prim20_freq = __gieee80211_channel_info[chan_idx].center_freq;
	if (channel_info.band == 0) {
		if (channel_info.type == 0)
			channel_info.center1_freq = channel_info.prim20_freq;
		else if (channel_info.type == 1) {
			if (__gieee80211_channel_info[chan_idx].channel_no <= 3)
				channel_info.center1_freq = channel_info.prim20_freq + 10;
			else if (__gieee80211_channel_info[chan_idx].channel_no >= 12)
				channel_info.center1_freq = channel_info.prim20_freq - 10;
			else {
				if (__gieee80211_channel_bw[bw_idx].index == 1)
					channel_info.center1_freq = channel_info.prim20_freq - 10;
				else if (__gieee80211_channel_bw[bw_idx].index == 2)
					channel_info.center1_freq = channel_info.prim20_freq + 10;
				else
					return -1;
			}
		}
		else {
			return -1;
		}
	}
	else {
		if (channel_info.type == 0)
			channel_info.center1_freq = channel_info.prim20_freq;
		else if (channel_info.type == 1) {
			if (__gieee80211_channel_bw[bw_idx].index == 1)
				channel_info.center1_freq = channel_info.prim20_freq - 10;
			else if (__gieee80211_channel_bw[bw_idx].index == 2)
				channel_info.center1_freq = channel_info.prim20_freq + 10;
			else
				return -1;
		}
		else if (channel_info.type == 2) {
			if (__gieee80211_channel_bw[bw_idx].index == 3)
				channel_info.center1_freq = channel_info.prim20_freq - 10;
			else if (__gieee80211_channel_bw[bw_idx].index == 4)
				channel_info.center1_freq = channel_info.prim20_freq + 10;
			else if (__gieee80211_channel_bw[bw_idx].index == 5)
				channel_info.center1_freq = channel_info.prim20_freq - 30;
			else if (__gieee80211_channel_bw[bw_idx].index == 6)
				channel_info.center1_freq = channel_info.prim20_freq + 30;
			else
				return -1;
		}
		else {
			return -1;
		}
	}
	channel_info.center2_freq = 0;
	channel_info.flags = 0;
	channel_info.tx_power = 127;
	channel_info.index = 0;

	ztop_log_info("80211_channel_set:: band:%d type:%d prim20_freq:%d center1_freq:%d center2_freq:%d flags:%d tx_power:%d",
		channel_info.band, channel_info.type, channel_info.prim20_freq, channel_info.center1_freq,
		channel_info.center2_freq, channel_info.flags, channel_info.tx_power);

	return zt_msg_channel_set((struct hif_node_st*)handle, &channel_info, &channel_ans);
}

/* This is a probe request header */
static uint8_t __dbg_tx_send_head[] = {
	0x40, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x11, 0x22, 0x33, 0x44, 0x55,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00
};

ZT_DLL_EXPORT int zt_mp_80211_packet_send(void* handle, uint16_t seq_num, uint16_t len)
{
	int i;
	int pos;
	int length;
	int tot_len;
	int tx_desc_size;
	uint8_t* send_buffer;
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	if (len < sizeof(__dbg_tx_send_head)) {
		ztop_log_info("[%s]: Send packet len must bigger than %llu", __func__, sizeof(__dbg_tx_send_head));
		return -1;
	}
	length = len - sizeof(__dbg_tx_send_head);
	tx_desc_size = hif_node->drv_ops->tx_desc_size;
	tot_len = tx_desc_size + len;
	send_buffer = zt_kzalloc(tot_len);
	if (send_buffer == NULL) {
		ztop_log_info("[%s]: No memory for soft tx", __func__);
		return -2;
	}

	hif_node->drv_ops->fill_tx_desc(hif_node, send_buffer, len);
	memcpy(&send_buffer[tx_desc_size], __dbg_tx_send_head, sizeof(__dbg_tx_send_head));
	pos = tx_desc_size + sizeof(__dbg_tx_send_head);
	for (i = 0; i < length; i++)
		send_buffer[pos++] = i;

	send_buffer[tx_desc_size + sizeof(__dbg_tx_send_head) - 2] = ((seq_num << 4)) & 0xFF;
	send_buffer[tx_desc_size + sizeof(__dbg_tx_send_head) - 1] = ((seq_num << 4) >> 8) & 0xFF;
	if (zt_hif_io_write_data(hif_node, send_buffer, tot_len, MGT_QUEUE_INX, NULL, NULL, NULL) < 0) {
		ztop_log_err("test send data error, count = %d", i);
		zt_kfree(send_buffer);
		return -3;
	}

	zt_kfree(send_buffer);
	return 0;
}

ZT_DLL_EXPORT int zt_mp_trx_ctrl(void* handle, uint8_t rf_ch, uint8_t mode, uint8_t state)
{
    uint8_t need_ack = 0;
    uint8_t result = 0;
    uint8_t send_buffer[3];
    int ret;
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	if (hif_node->hif_dev.pid == 0x9611) {
		return 0;
	}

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


ZT_DLL_EXPORT int zt_mp_always_test_cfg_handle(void* handle, char** param, int param_num)
{
	int ret = 0;
	struct always_cfg always_cfg = { 0 };
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	/*
	 * 1¡¢always tx on 1000(txcnt) 1000(txdelay) 1000(len) 0(agg) 0(mpdu cnt) 0(data_type:0,1,2)
	 * 2¡¢alwags tx off
	 * 3¡¢always rx on 00:00:00:00:00:00
	 * 4¡¢always rx off
	 */
	if (param_num < 4) {
		return -1;
	}
	if (strcmp(param[2], "tx") == 0) {     /*  tx prase */
		always_cfg.down_up = 1;
		if (strcmp(param[3], "on") == 0) {
			always_cfg.tx.on = 1;
			if (param_num < 5) {

				return -1;
			}
			always_cfg.tx.frame_cnt = zt_atoi(param[4]);
			if (param_num < 6) {
				return -1;
			}
			always_cfg.tx.tx_delay = zt_atoi(param[5]);
			if (param_num < 7) {
				return -1;
			}
			always_cfg.tx.frame_len = zt_atoi(param[6]);
			if (param_num > 8) {
				always_cfg.tx.is_agg = zt_atoi(param[7]);
				if (param_num < 9) {
					return -1;
				}
				always_cfg.tx.mpdu_cnt = zt_atoi(param[8]);
				always_cfg.tx.data_type = zt_atoi(param[9]);
			}
		}
		else if (strcmp(param[3], "off") == 0) {
			always_cfg.tx.on = 0;
		}
		else {
			ztop_log_info("always handler err param[3]:%s\r\n", param[3]);
		}
	}
	else if (strcmp(param[2], "rx") == 0) {
		always_cfg.down_up = 0;
		if (strcmp(param[3], "on") == 0) {
			always_cfg.rx.on = 1;
			if (param_num < 6) {
				return -1;
			}
		}
		else if (strcmp(param[3], "off") == 0) {
			always_cfg.rx.on = 0;
		}
		else {
			ztop_log_info("always handler err\r\n");
		}
	}
	else {
		ztop_log_info("always handler err txrx\r\n");
	}


	return zt_dbg_always_test_config(hif_node, &always_cfg);
}

ZT_DLL_EXPORT int zt_mp_msg_tsensor_set(void* handle, uint8_t enable)
{
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	if (hif_node->hif_dev.pid == 0x9611) {
		return 0;
	}

	return zt_dbg_ctrl_tsensor_handle(hif_node, enable);
}

ZT_DLL_EXPORT int zt_mp_trx_test_rx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
    uint8_t need_ack = 0;
    uint8_t cfm;
    struct trx_test_cfg trx_test = { 0 };
    struct trx_test_cfg* trx_test_cfg = &trx_test;
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    trx_test_cfg->down_up = 0;

    if (strcmp(params->params[params->cur_para_idx].str, "on") == 0) {
        trx_test_cfg->rx.on = 1;
        params->cur_para_idx++;
        sscanf(params->params[params->cur_para_idx].str, "%hhX:%hhX:%hhX:%hhX:%hhX:%hhX",
               &trx_test_cfg->rx.mac[0], &trx_test_cfg->rx.mac[1], &trx_test_cfg->rx.mac[2],
               &trx_test_cfg->rx.mac[3], &trx_test_cfg->rx.mac[4], &trx_test_cfg->rx.mac[5]);
    } else if (strcmp(params->params[params->cur_para_idx].str, "off") == 0) {
        trx_test_cfg->rx.on = 0;
    } else {
        ztop_log_err("trx_test_rx_handle handler err\r\n");
    }

    ztop_log_info("always set ok. on:%u,  %x:%x:%x:%x:%x:%x\r\n",
                  trx_test_cfg->rx.on,
                  trx_test_cfg->rx.mac[0], trx_test_cfg->rx.mac[1], trx_test_cfg->rx.mac[2],
                  trx_test_cfg->rx.mac[3], trx_test_cfg->rx.mac[4], trx_test_cfg->rx.mac[5]);

    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_TEST, trx_test_cfg, sizeof(struct trx_test_cfg), &cfm, sizeof(cfm));

    if (ret < 0) {
        ztop_log_err("trx_test_rx_handle err\r\n");
        return -1;
    }

    return 0;
}

ZT_DLL_EXPORT int zt_mp_trx_test_rx_per_stat_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;
	int ret = 0;

	char* s_val;
	uint32_t val;
	uint32_t rx_pkt_total_cnt;

	struct rx_per_stat per_stat;

	struct trx_hw_stat trx_stat;

	int write_size;
	uint32_t o_buf_size = 128;
	uint8_t* o_buf = NULL;

	/*
	 * 1. rx_per [rx_pkt_total_cnt]
	 */
	s_val = params->params[params->cur_para_idx].str;
	ztop_log_err("s_val = %s\r\n",s_val);
	if (sscanf(s_val, "%d", &val) != 1) {
		ztop_log_err("ctrl rx per param rx_pkt_total_cnt value error\r\n");
		return -1;
	}
	rx_pkt_total_cnt = val;

	o_buf = malloc(o_buf_size);
	if (o_buf == NULL) {
		ztop_log_err("alloc mem[size:%u] fail, when handle rx per cmd\r\n", o_buf_size);
		return -1;
	}
	write_size = 0;
#if 0
	ret = ztop_msg_rx_per_set(hif_node, rx_pkt_total_cnt, &per_stat);
	if (ret == 0) {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "mac_rx_ok_count: %u.\r\n", per_stat.mac_rx_ok_count);
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "rx_per: %u%%.\r\n", per_stat.rx_per);
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "rx per stat set ok.\r\n");
	}
	else {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "rx per stat set failed\r\n");
	}
#else

	ret = zt_mp_trx_hard_stat_get(hif_node, &trx_stat);
	if (ret == 0) {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "mac_rx_ok_count: %u.\r\n", trx_stat.mac_rx_ok_count);
	}
	else {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "trx hard stat get failed\r\n");
	}

#endif
	o_buf[write_size] = '\0';
	*out_buf = o_buf;
	*out_buf_len = write_size;

	return ret;
}


ZT_DLL_EXPORT int zt_mp_cal_rf_cal_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
	char* s_cal_type, * s_cmd_idx, * s_params;
	int cal_param_num, i;
	struct rf_cal_info_req req = { 0 };
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	if (params->params_cnt < 3) { /* cal_type cmd_idx params...  */
		ztop_log_err("cal rf_cal param must be more or equal than 3\r\n");
		return -1;
	}


	s_cal_type = params->params[params->cur_para_idx].str;
	if (s_cal_type == NULL) {
		ztop_log_err("Error: s_cal_type is NULL.\r\n");
		return -1;
	}
	ztop_log_err("s_cal_type address = %p£¬value = %s\r\n", (void*)s_cal_type, s_cal_type);

	req.cal_type = cal_type_parse(s_cal_type);
	if (req.cal_type == 0xff) {
		ztop_log_err("cal rf_cal invalid cal type:%s\r\n", s_cal_type);
		return -1;
	}

	s_cmd_idx = params->params[params->cur_para_idx + 1].str;
	if (s_cmd_idx == NULL) {
		ztop_log_err("Error: s_cmd_idx is NULL.\r\n");
		return -1;
	}
	else {
		ztop_log_err("s_cmd_idx address = %p£¬value = %s\r\n", (void*)s_cmd_idx, s_cmd_idx);
	}

	if (req.cal_type == 0) {
		//vcm
		if (strcmp(s_cmd_idx, "set_dflt") == 0) {
			req.cmd_idx = 0;
		}
		else {
			req.cmd_idx = (uint8_t)simple_strtol(s_cmd_idx, NULL, 10);
		}
	}
	else if (req.cal_type == 1) {
		//txdc
		if (strcmp(s_cmd_idx, "reset") == 0) {
			req.cmd_idx = 0;
		}
		else if (strcmp(s_cmd_idx, "set_dflt") == 0) {
			req.cmd_idx = 1;
		}
		else {
			req.cmd_idx = (uint8_t)simple_strtol(s_cmd_idx, NULL, 10);
		}
	}
	else {
		req.cmd_idx = (uint8_t)simple_strtol(s_cmd_idx, NULL, 10);
	}
	params->cur_para_idx = params->cur_para_idx + 2;
	params->params_cnt = params->params_cnt - 2;
	cal_param_num = params->params_cnt;
	if (cal_param_num > CAL_PARAM_MAX_NUM) {
		ztop_log_err("cal rf_cal params cnt[%u] is ovet the max[%u]\r\n", cal_param_num, CAL_PARAM_MAX_NUM);
		return -1;
	}

	for (i = 0; i < cal_param_num; i++) {
		ztop_log_err("i = %d, address = %p, value = %s\r\n", i, (void*)params->params[params->cur_para_idx + i].str, params->params[params->cur_para_idx + i].str);
		s_params = params->params[params->cur_para_idx + i].str;
		req.params[i] = simple_strtol(s_params, NULL, 10);
	}
	if (ztop_msg_rf_cal(hif_node, &req) != 0) {
		ztop_log_err("cal rf_cal run failed\r\n");
		return -1;
	}

	ztop_log_info("cal rf_cal run ok\r\n");
	return 0;
}

ZT_DLL_EXPORT int zt_mp_trx_test_trx_stat_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
	int ret = 0;
	struct trx_stat trx_stat;
	struct hif_node_st* hif_node = (struct hif_node_st*)handle;

	int write_size;
	uint32_t o_buf_size = 256;
	uint8_t* o_buf = malloc(o_buf_size);

	if (o_buf == NULL) {
		ztop_log_err("alloc mem[size:%u] fail, when handle trx stat cmd\r\n", o_buf_size);
		return -1;
	}

	write_size = 0;

	printf("params->params[params->cur_para_idx].str  === %s\n", params->params[params->cur_para_idx].str);

	/*
	 * 1. trx_stat soft
	 * 2. trx_stat hard
	 * 3. trx_stat reset
	 */
	if (strcmp(params->params[params->cur_para_idx].str, "soft") == 0) {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "rx_packet: %u.\r\n", ztop_rx_mpdu_cnt_get());
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "soft trx statistics ok.\r\n");

		ret = 0;
	}
	else if (strcmp(params->params[params->cur_para_idx].str, "hard") == 0) {
		ret = zt_dbg_trx_stat_get(hif_node, &trx_stat);

		if (ret == 0) {
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "mac_tx_count: %u.\r\n", trx_stat.mac_tx_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "phy_tx_count: %u.\r\n", trx_stat.phy_tx_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "mac_rx_ok_count: %u.\r\n", trx_stat.mac_rx_ok_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "mac_rx_err_count: %u.\r\n", trx_stat.mac_rx_err_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "phy_rx_ok_count: %u.\r\n", trx_stat.phy_rx_ok_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "phy_rx_err_count: %u.\r\n", trx_stat.phy_rx_err_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "phy_rx_ok_count: %u.\r\n", trx_stat.phy_rx_ok_count);
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "hard trx statistics ok.\r\n");
		}
		else {
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "trx hard stat get failed\r\n");
		}
	}
	else if (strcmp(params->params[params->cur_para_idx].str, "reset") == 0) {
		ztop_rx_stat_clear();
		ret = ztop_msg_trx_stat_reset(hif_node, NULL);
		if (ret == 0) {
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "reset trx statistics ok.\r\n");
		}
		else {
			write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "trx stat reset failed\r\n");
		}
	}
	else {
		write_size += scnprintf(o_buf + write_size, o_buf_size - write_size, "trx statistics param unsupported.\r\n");
		ret = -1;
	}

	o_buf[write_size] = '\0';
	*out_buf = o_buf;
	*out_buf_len = write_size;
	return ret;
}



ZT_DLL_EXPORT int zt_mp_trx_test_macbyp_tx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
    uint8_t need_ack = 0;
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;
    uint8_t cfm;
    char* s_val;
    int ret = 0;

    struct macbyp_tx_param tx_param;
    struct macbyp_tx_param* tx_param_cfg = (struct macbyp_tx_param*)malloc(sizeof(struct macbyp_tx_param));

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp(s_val, "2G") == 0) {
        tx_param.band = 0x0;
    }
    else if (ztop_strcmp(s_val, "5G") == 0) {
        tx_param.band = 0x1;
    }
    else {
        ztop_log_err("trx macbyp_tx param band value error.\r\n");
        return -1;
    }
    params->cur_para_idx++;

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp(s_val, "tx_en") == 0) {
        tx_param.tx_en = 0x1;
    }
    else if (ztop_strcmp(s_val, "tx_dis") == 0) {
        tx_param.tx_en = 0x0;
    }
    else {
        ztop_log_err("trx macbyp_tx param band value error.\r\n");
        return -1;
    }
    params->cur_para_idx++;

    ret = ztop_rrm_cfg_macbyp_tx_handle(params, &tx_param);
    if (ret < 0) {
        ztop_log_err("ztop_rrm_cfg_macbyp_tx_handle error.\r\n");
        return ret;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp("ant_set", s_val) == 0) {
        params->cur_para_idx++;
        s_val = params->params[params->cur_para_idx].str;
        tx_param.ant_set = (uint8_t)simple_strtol(s_val, NULL, 0);
        params->cur_para_idx++;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp("frame_len", s_val) == 0) {
        params->cur_para_idx++;
        s_val = params->params[params->cur_para_idx].str;
        tx_param.frame_len = (uint32_t)simple_strtol(s_val, NULL, 0);
        params->cur_para_idx++;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp("frame_gap", s_val) == 0) {
        params->cur_para_idx++;
        s_val = params->params[params->cur_para_idx].str;
        tx_param.interframe_delay = (uint32_t)simple_strtol(s_val, NULL, 0);
        params->cur_para_idx++;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp("tpc_code", s_val) == 0) {
        params->cur_para_idx++;
        s_val = params->params[params->cur_para_idx].str;
        tx_param.tpc_code = (uint16_t)simple_strtol(s_val, NULL, 0);
        params->cur_para_idx++;
    }

    s_val = params->params[params->cur_para_idx].str;
    if (ztop_strcmp("center_freq", s_val) == 0) {
        params->cur_para_idx++;
        s_val = params->params[params->cur_para_idx].str;
        tx_param.center_freq = (uint16_t)simple_strtol(s_val, NULL, 0);
        params->cur_para_idx++;
    }

    /*printf("tx_param details:\n");
    printf("band: %u\n", tx_param.band);
    printf("tx_en: %u\n", tx_param.tx_en);
    printf("format_mode: %u\n", tx_param.format_mode);
    printf("mcs: %u\n", tx_param.mcs);
    printf("bw: %u\n", tx_param.bw);
    printf("pre_type: %u\n", tx_param.pre_type);
    printf("nss: %u\n", tx_param.nss);
    printf("gi: %u\n", tx_param.gi);
    printf("ltf: %u\n", tx_param.ltf);
    printf("dcm: %u\n", tx_param.dcm);
    printf("ant_set: %u\n", tx_param.ant_set);
    printf("fec_coding: %u\n", tx_param.fec_coding);
    printf("center_freq: %u\n", tx_param.center_freq);
    printf("frame_len: %u\n", tx_param.frame_len);
    printf("interframe_delay: %u\n", tx_param.interframe_delay);*/
    ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_MACBYP_TX_TEST, &tx_param, sizeof(struct macbyp_tx_param), &cfm, sizeof(cfm));

    if (ret < 0) {
        ztop_log_err("trx_test_tx_handle is null\r\n");
        return -1;
    }

    return ret;

}

ZT_DLL_EXPORT int zt_mp_ctrl_rx_ant_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
    uint8_t need_ack = 0;
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;
    char* s_val;
    uint32_t val;

	if (hif_node->hif_dev.pid == 0x9611) {
		*out_buf_len = 0;
		return 0;
	}
    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    s_val = params->params[params->cur_para_idx].str;
    printf("s_val=%s\n", s_val);
    if (sscanf(s_val, "0x%x", &val) != 1) {
        ztop_log_err("ctrl rx ant param value error\r\n");
        return -1;
    }

    if (params->params_cnt != 1) {
        ztop_log_err("ctrl rx ant param value need only 1\r\n");
        return -1;
    }

    uint8_t cfm;

    uint8_t val8 = (uint8_t)val;

    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_RX_ANT_SET, &val8, sizeof(uint8_t), &cfm, sizeof(uint8_t));

    if (ret < 0) {
        ztop_log_err("ctrl rx ant msg failed\r\n");
        return -1;
    }

    ztop_log_info("ctrl rx ant set [%u] ok\r\n", val);

    return 0;
}


ZT_DLL_EXPORT int zt_mp_trx_test_tx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len)
{
    uint8_t need_ack = 0;
    uint8_t cfm;
    struct trx_test_cfg trx_test = { 0 };
    struct trx_test_cfg* trx_test_cfg = &trx_test;

    /*
     * 1. tx on 1000(txcnt) 1000(txdelay) 1000(len) 0(agg) 0(mpdu cnt) 0(data_type)
     * 2. tx off
     */
    struct hif_node_st* hif_node = (struct hif_node_st*)handle;

    if (hif_node->hif_dev.pid == 0x9611) {
        need_ack = 1;
    }
    trx_test_cfg->down_up = 1;

    if (strcmp(params->params[params->cur_para_idx].str, "on") == 0) {
        trx_test_cfg->tx.on = 1;
        if (params->params_cnt < 5) {
            ztop_log_err("trx_test_tx param must be more or equal than 4, set tx times\r\n");
            return -1;
        }
        params->cur_para_idx++;
        trx_test_cfg->tx.frame_cnt = zt_get_num(params->params[params->cur_para_idx].str);
        params->cur_para_idx++;
        trx_test_cfg->tx.tx_delay = zt_get_num(params->params[params->cur_para_idx].str);
        params->cur_para_idx++;
        trx_test_cfg->tx.frame_len = zt_get_num(params->params[params->cur_para_idx].str);
        params->cur_para_idx++;
        if (params->params_cnt > 5) {
            trx_test_cfg->tx.is_agg = zt_get_num(params->params[params->cur_para_idx].str);
            if (params->params_cnt < 8) {
                ztop_log_err("trx_test_cfg param must be more or equal than 8, set mpdu cnt\r\n");
                return -1;
            }
            params->cur_para_idx++;
            trx_test_cfg->tx.mpdu_cnt = zt_get_num(params->params[params->cur_para_idx].str);
            params->cur_para_idx++;
            trx_test_cfg->tx.data_type = zt_get_num(params->params[params->cur_para_idx].str);
        }
    } else if (strcmp(params->params[params->cur_para_idx].str, "off") == 0) {
        trx_test_cfg->tx.on = 0;
    } else {
        ztop_log_err("trx_test_tx_handle handler err param[3]:%s\r\n", params->params[params->cur_para_idx].str);
    }

    ztop_log_info("always set ok. frame_cnt:%u, frame_len:%u, on:%u, agg:%u, mpdu_cnt%u, txdelay:%u, data_type:%d\r\n",
    trx_test_cfg->tx.frame_cnt, trx_test_cfg->tx.frame_len,
    trx_test_cfg->tx.on, trx_test_cfg->tx.is_agg, trx_test_cfg->tx.mpdu_cnt,
    trx_test_cfg->tx.tx_delay, trx_test_cfg->tx.data_type);

    if (!trx_test_cfg) {
        ztop_log_err("trx_test_tx_handle is null\r\n");
        return -1;
    }

    ztop_memcpy(trx_test_cfg, &trx_test, sizeof(trx_test));

    int ret = zt_hif_cmd_write_debug(hif_node, need_ack, ZT_CORE_DBG_TRX_TEST, &trx_test, sizeof(trx_test), &cfm, sizeof(uint8_t));

    if (ret < 0) {
        ztop_log_err("trx_test_tx_handle failed\r\n");
        return -1;
    }

    return 0;
}

