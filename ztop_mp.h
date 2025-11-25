#ifndef __ZT9612_MP_H__
#define __ZT9612_MP_H__

#ifdef __cplusplus
extern "C" {
#endif


#include <stdint.h>
#include <stdbool.h>

#define ZT_DLL_EXPORT  __declspec(dllexport)

#pragma pack(1)

enum firmware_type {
    FIRMWARE_TYPE_WIFI_ONLY,
    FIRMWARE_TYPE_BT_ONLY,
    FIRMWARE_TYPE_COMBO
};

struct trx_hw_stat {
	uint32_t mac_tx_count;
	uint32_t phy_tx_count;
	uint32_t mac_rx_ok_count;
	uint32_t mac_rx_err_count;
	uint32_t phy_rx_ok_count;
	uint32_t phy_rx_err_count;
};

struct fw_tx_stat {
	uint32_t tx_cnt;
	uint16_t length;
	uint8_t  agg;
	uint16_t mpdu_cnt;
	uint16_t tx_delay;
};

//struct he_rate {
//	uint8_t mcs;
//	uint8_t bw;
//	uint8_t nss;
//	uint8_t gi;
//	uint8_t ltf;
//	uint8_t dcm;
//};

struct trx_test_cfg {
    uint8_t down_up;
    union {
        struct tx_test {
            uint8_t on;
            uint8_t is_agg;
            uint16_t frame_len;
            uint32_t frame_cnt;
            uint16_t tx_delay;
            uint8_t mpdu_cnt;
            uint8_t data_type;
        } tx;
        struct rx_test {
            uint8_t on;
            uint8_t mac[6];
        } rx;
    };
};

struct str_struct;
struct he_rate;

#pragma pack()

/// <summary>
/// 获取DLL版本
/// </summary>
/// <returns>version</returns>
ZT_DLL_EXPORT const char* zt_mp_dll_version(void);

/// <summary>
/// 查找设备信息
/// </summary>
/// <param name="vid"></param>
/// <param name="pid"></param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_device_info_find(uint16_t vid, uint16_t pid);

/// <summary>
/// 打开usb并fwdl
/// </summary>
/// <param name="vid">vid</param>
/// <param name="pid">pid</param>
/// <param name="firmware">fw path</param>
/// <returns>handle</returns>
ZT_DLL_EXPORT void* zt_mp_usb_open(uint16_t vid, uint16_t pid, const char* firmware);

ZT_DLL_EXPORT void* zt_mp_uart_open(int com_idx, int baudrate, int bytesize, int stopbits, int parity,
                                         int fw_type, const char* firmware);

/// <summary>
/// 
/// </summary>
/// <param name="handle">handle</param>
ZT_DLL_EXPORT void zt_mp_usb_close(void* handle);
ZT_DLL_EXPORT void zt_mp_uart_close(void* handle);

/// <summary>
/// 进入mp模式
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mode">1表示进入mp，0退出</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_mp_ctrl(void* handle, uint8_t mode);

/// <summary>
/// tx发包 (旧)
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mode">0:carrier，1:SingleTone，2:soft</param>
/// <param name="fw_tx_stat">fw_tx_stat</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_tx_start(void* handle, uint8_t mode, struct fw_tx_stat* fw_tx_stat);

/// <summary>
/// tx停止发包 (旧)
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mode">0x00</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_tx_stop(void* handle, uint8_t mode);

/// <summary>
/// rx收包 (旧)
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mode">0x01</param>
/// <param name="mac">略</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_rx_start(void* handle, uint8_t mode, uint8_t* mac);

/// <summary>
/// rx停止收包 (旧)
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mode">0x00</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_rx_stop(void* handle, uint8_t mode);

/// <summary>
/// 硬件统计收发包数
/// </summary>
/// <param name="handle">handle</param>
/// <param name="trx_stat">返回的包数</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_trx_hard_stat_get(void* handle, struct trx_hw_stat* trx_stat);

/// <summary>
/// 硬件重置收发包数
/// </summary>
/// <param name="handle">handle</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_trx_hard_stat_reset(void* handle);

/// <summary>
/// 软件统计收发包数
/// </summary>
/// <param name="handle">handle</param>
/// <param name="tx_count">返回tx包数</param>
/// <param name="rx_count">返回rx包数</param>
/// <param name="rx_err_count">返回rx错包数</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_trx_soft_stat_get(void* handle, uint32_t* tx_count, uint32_t* rx_count, uint32_t* rx_err_count);

/// <summary>
/// 软件重置收发包数
/// </summary>
/// <param name="handle">handle</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_trx_soft_stat_reset(void* handle);

/// <summary>
/// 频率校准设置
/// </summary>
/// <param name="handle">handle</param>
/// <param name="value">校准值</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_xtal_freq_cal_set(void* handle, uint16_t value);

/// <summary>
/// 获取频率校准
/// </summary>
/// <param name="handle">handle</param>
/// <param name="pvalue">返回校准值</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_xtal_freq_cal_get(void* handle, uint16_t* pvalue);

/// <summary>
/// 获取温度
/// </summary>
/// <param name="handle">handle</param>
/// <param name="pvalue">返回温度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_temperature_get(void* handle, uint16_t* pvalue);

/// <summary>
/// 寄存器读
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">返回值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_reg_read(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len);

/// <summary>
/// 寄存器写
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">写入值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_reg_write(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len);

/// <summary>
/// 内存读
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">返回值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_mem_read(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len);

/// <summary>
/// 内存写
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">写入值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_mem_write(void* handle, uint32_t addr, uint8_t* buffer, uint32_t len);

/// <summary>
/// 读取efuse剩余空间
/// </summary>
/// <param name="handle">handle</param>
/// <param name="size">返回空间数</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_free_physpace_get(void* handle, uint16_t* size);

/// <summary>
/// 逻辑读efuse
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">返回值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_logic_read(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len);

/// <summary>
/// 逻辑写efuse
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">写入值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_logic_write(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len);

/// <summary>
/// 物理读efuse
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">返回值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_physical_read(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len);

/// <summary>
/// 物理写efuse
/// </summary>
/// <param name="handle">handle</param>
/// <param name="addr">地址</param>
/// <param name="buffer">写入值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_physical_write(void* handle, uint16_t addr, uint8_t* buffer, uint16_t len);

/// <summary>
/// 单个efuse读
/// </summary>
/// <param name="handle">handle</param>
/// <param name="sub_cmd">命令字 (Mac/Vid/Pid/Manufature/Product/FreqCal/TempCal/Thermal/ChannelPlan/PowerCal/VCM)</param>
/// <param name="buffer">返回值</param>
/// <param name="len"></param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_get(void* handle, uint8_t sub_cmd, uint8_t* buffer, uint16_t len);

/// <summary>
/// 单个efuse写
/// </summary>
/// <param name="handle">handle</param>
/// <param name="sub_cmd">命令字 (Mac/Vid/Pid/Manufature/Product/FreqCal/TempCal/Thermal/ChannelPlan/PowerCal/VCM)</param>
/// <param name="buffer">写入值</param>
/// <param name="len">长度</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_efuse_set(void* handle, uint8_t sub_cmd, uint8_t* buffer, uint16_t len);

/// <summary>
/// 11bga速率
/// </summary>
/// <param name="handle">handle</param>
/// <param name="rate">rate索引0~11：1/2/5.5/11/6/9/12/18/24/36/48/54</param>
/// <param name="bw">带宽索引0：20M</param>
/// <param name="preamble_type">前导码索引，0：short / 1：long</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_leagcy_rate(void* handle, uint8_t rate, uint8_t bwIdx, uint8_t preamble_type);

/// <summary>
/// 11n速率
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mcs">rate索引0~15：mcs0~mcs15</param>
/// <param name="bw">带宽索引0~2：20M/40M-/40M+  -下偏10，+上偏10</param>
/// <param name="gi">保护间隔索引，0：short / 1：long</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_ht_rate(void* handle, uint8_t mcs, uint8_t bwIdx, uint8_t gi);

/// <summary>
/// 11ac速率
/// </summary>
/// <param name="handle">handle</param>
/// <param name="mcs">rate索引 0~8 / 0~9，20M mcs0~mcs8 / 40M mcs0~mcs9</param>
/// <param name="bw">带宽索引0~6：20M/40M-/40M+/80M-/80M+/80M--/80M++  -下偏10，+上偏10，--下偏30，++上偏30</param>
/// <param name="nss">流数 0：单流 / 1：双流</param>
/// <param name="gi">保护间隔索引，0：short / 1：long</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_vht_rate(void* handle, uint8_t mcs, uint8_t bwIdx, uint8_t nss, uint8_t gi);

/// <summary>
/// 11ax_su/11ax_ersu速率
/// </summary>
/// <param name="handle">handle</param>
/// <param name="he_mode">5:su / 7:er_su</param>
/// <param name="he_rate">he_rate，gi索引0~2，ltf索引0~2，dcm索引 0:dis / 1:en</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_he_rate(void* handle, uint8_t he_mode, struct he_rate* he_rate);

/// <summary>
/// 前向纠错编码
/// </summary>
/// <param name="handle">handle</param>
/// <param name="fec_coding">0:bcc / 1:ldpc</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_fec_coding(void* handle, uint8_t fec_coding);

/// <summary>
/// 
/// </summary>
/// <param name="handle"></param>
/// <param name="cfg">mp disable,传0</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_stbc_handle(void* handle, uint8_t cfg);

/// <summary>
/// 天线数量和配置
/// </summary>
/// <param name="handle">handle</param>
/// <param name="ntx">0:单 / 1:双</param>
/// <param name="antanset">0:WF / 1:WF1 / 2:both</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_ntx_antanset(void* handle, uint8_t ntx, uint8_t antanset);

/// <summary>
/// 功率
/// </summary>
/// <param name="handle">handle</param>
/// <param name="tpc_idx">功率索引0~49，默认10</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_tpc_code(void* handle, uint8_t tpc_idx);

/// <summary>
/// 
/// </summary>
/// <param name="handle"></param>
/// <param name="chan_idx"></param>
/// <param name="bw_idx"></param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_80211_channel_set(void* handle, uint8_t chan_idx, uint8_t bw_idx);

/// <summary>
/// tx手动发包
/// </summary>
/// <param name="handle">handle</param>
/// <param name="seq_num">包数量</param>
/// <param name="len">包长</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_80211_packet_send(void* handle, uint16_t seq_num, uint16_t len);


/// <summary>
/// rf开关设置
/// echo "ctrl trx_ctrl 1 trx off" > /sys/kernel/debug/ztop/hif0/debug => 关闭WF0通路
/// echo "ctrl trx_ctrl 2 trx off" > /sys/kernel/debug/ztop/hif0/debug => 关闭WF1通路
/// echo "ctrl trx_ctrl 1 trx on" > / sys/kernel/debug/ztop/hif0/debug => 打开WF0通路
/// echo "ctrl trx_ctrl 2 trx on" > / sys/kernel/debug/ztop/hif0/debug => 打开WF1通路
/// </summary>
/// <param name="handle">hif_node</param>
/// <param name="rf_ch">1:WF0/2:WF1</param>
/// <param name="mode">1:tx/2:rx/3:trx</param>
/// <param name="state">0:off/1:on</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_trx_ctrl(void* handle, uint8_t rf_ch, uint8_t mode, uint8_t state);

/// <summary>
/// TRX命令 (fw162)
/// </summary>
/// <param name="handle">handle</param>
/// <param name="param">
/// 1、always tx on 1000(txcnt) 1000(txdelay) 1000(len) 0(agg) 0(mpdu cnt) 0(data_type:0,1,2)
/// 2、alwags tx off
/// 3、always rx on 00:00:00:00:00:00
/// 4、always rx off
/// </param>
/// <param name="param_num">参数数量</param>
/// <returns>0表示成功</returns>
ZT_DLL_EXPORT int zt_mp_always_test_cfg_handle(void* handle, char** param, int param_num);


/// <summary>
/// 打开/关闭 温度检测，在温度变化大于20°的时候，重新做一下cmu calibration
/// </summary>
/// <param name="handle">handle</param>
/// <param name="enable">0x1 / 0x0</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_msg_tsensor_set(void* handle, uint8_t enable);

/// <summary>
/// 新rx启动
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">rx cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len">log len</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_trx_test_rx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// rx_per统计
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">rx per cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len"></param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_trx_test_rx_per_stat_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// 控制wf开关
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">wf cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len">log len</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_cal_rf_cal_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// rx统计
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">rx stat cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len">log len</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_trx_test_trx_stat_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// tx macbypass
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">tx macbypass cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len">log len</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_trx_test_macbyp_tx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// 控制rx天线
/// </summary>
/// <param name="handle">handle</param>
/// <param name="params">rx ant cmds</param>
/// <param name="out_buf">logs</param>
/// <param name="out_buf_len">log len</param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_ctrl_rx_ant_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

/// <summary>
/// 常规TX命令
/// 1. tx on 1000(txcnt)1000(txdelay)1000(len)0(agg)0(mpdu cnt) 0(data_type)
/// 2. tx off
/// </summary>
/// <param name="handle"></param>
/// <param name="params"></param>
/// <param name="out_buf"></param>
/// <param name="out_buf_len"></param>
/// <returns></returns>
ZT_DLL_EXPORT int zt_mp_trx_test_tx_handle(void* handle, struct str_struct* params, uint8_t** out_buf, uint32_t* out_buf_len);

ZT_DLL_EXPORT int zt_mp_power_code(void* handle, uint8_t wf0_2g_power, uint8_t wf0_5g_power, uint8_t wf1_2g_power, uint8_t wf1_5g_power);
ZT_DLL_EXPORT int zt_mp_get_power_code(void* handle, uint8_t* wf0_2g_power, uint8_t* wf0_5g_power, uint8_t* wf1_2g_power, uint8_t* wf1_5g_power);
ZT_DLL_EXPORT int zt_mp_set_lpf_code(void* handle, uint8_t rate_idx, uint8_t power_idx);
ZT_DLL_EXPORT int zt_mp_get_lpf_code(void* handle, uint8_t rate_idx, uint8_t* power_idx);

ZT_DLL_EXPORT int zt_ini_custom_zt9612(const char* filename, void* data);

//BT single tone
ZT_DLL_EXPORT int zt_mp_blue_tx_start(void* handle, uint16_t mode, uint16_t idx);
ZT_DLL_EXPORT int zt_mp_blue_tx_stop(void* handle, uint16_t mode);

/* btmp function interface */
ZT_DLL_EXPORT int zt_mp_btcore_read_soc_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_write_soc_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_read_rf_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_write_rf_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_read_ble_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_write_ble_rigister(void *handle, uint32_t addr, uint32_t *val);
ZT_DLL_EXPORT int zt_mp_btcore_test_mode_enable(void *handle);
ZT_DLL_EXPORT int zt_mp_btcore_hci_reset(void *handle);
ZT_DLL_EXPORT int zt_mp_btcore_get_version_info(void *handle);

ZT_DLL_EXPORT int zt_wf_hw_read_reg_exp(void *handle, unsigned int addr, void *buf, int read_size);
ZT_DLL_EXPORT int zt_wf_hw_write_reg_exp(void *handle, unsigned int addr, void *data, int write_size);
ZT_DLL_EXPORT int zt_bt_hw_read_reg_exp(void *handle, unsigned int addr, void *buf, int read_size);
ZT_DLL_EXPORT int zt_bt_hw_write_reg_exp(void *handle, unsigned int addr, void *data, int write_size);

/* only wifi serial */
ZT_DLL_EXPORT int zt_wifi_serial_open_fw_frame_send(void *handle);
ZT_DLL_EXPORT int zt_wifi_serial_close_fw_frame_send(void *handle);

ZT_DLL_EXPORT int zt_ini_custom_zt9612(const char *filename, void *data);

//BT Reset
ZT_DLL_EXPORT int zt_mp_btcore_set_hci_reset(void* handle);

//BLE TX/RX
ZT_DLL_EXPORT int zt_mp_btcore_ble_tx(void* handle);
ZT_DLL_EXPORT int zt_mp_btcore_ble_rx(void* handle);
ZT_DLL_EXPORT int zt_mp_btcore_ble_stop(void* handle, uint32_t *rx_count);

//BT TX/RX
ZT_DLL_EXPORT int zt_mp_btcore_bt_tx_start(void* handle);
ZT_DLL_EXPORT int zt_mp_btcore_bt_tx_stop(void* handle);
ZT_DLL_EXPORT int zt_mp_btcore_bt_rx_start(void* handle);
ZT_DLL_EXPORT int zt_mp_btcore_bt_rx_stop(void* handle, uint32_t* rx_count);

//BT BLE PARAM
ZT_DLL_EXPORT int zt_mp_btcore_set_channel(void* handle, uint8_t channel);
ZT_DLL_EXPORT int zt_mp_btcore_set_packet_type(void* handle, uint8_t packet_type);
ZT_DLL_EXPORT int zt_mp_btcore_set_payload_type(void* handle, uint8_t payload_type);
ZT_DLL_EXPORT int zt_mp_btcore_set_tx_packet_count(void* handle, uint16_t tx_packet_count);
ZT_DLL_EXPORT int zt_mp_btcore_set_whiten_coeff(void* handle, uint8_t coeff);
ZT_DLL_EXPORT int zt_mp_btcore_set_tx_gain_index(void* handle, int8_t index);
ZT_DLL_EXPORT int zt_mp_btcore_set_address(void* handle, uint64_t address);
ZT_DLL_EXPORT int zt_mp_btcore_set_rate(void* handle, uint8_t rate);
#ifdef __cplusplus
}
#endif

#endif // __ZT9612_MP_H__
