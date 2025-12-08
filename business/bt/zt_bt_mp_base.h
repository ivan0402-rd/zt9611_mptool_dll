#ifndef __BT_MP_BASE_H
#define __BT_MP_BASE_H

//#include <stdio.h>
//#include <string.h>
#include "zt_types.h"

//#include "foundation.h"

#define USE_CHAR_STR

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#define MAX_USERAWDATA_SIZE     64

#define EVT_HCI_VERSION         6
#define EVT_HCI_SUBVERSION      7
#define EVT_HCI_LMPVERSION      9
#define EVT_HCI_MANUFACTUR_ID   10
#define EVT_HCI_LMPSUBVERSION   12

#define version_build(buf, off)       (buf[off])
#define sub_version_buid(buf, off)    ((buf[off + 1] << 8) | buf[off])

#ifndef _FUNCIION_RETURN_
#define _FUNCIION_RETURN_

enum function_return_status {
	BT_FUNCTION_SUCCESS = 0,
	FUNCTION_ERROR,

	FUNCTION_HCISEND_ERROR,
	FUNCTION_HCISEND_STAUTS_ERROR,
	FUNCTION_PARAMETER_ERROR,
	FUNCTION_PARAMETER_INVALID_CHANNEL,
	FUNCTION_NO_SUPPORT,
	FUNCTION_TRX_STATUS_ERROR,
	FUNCTION_RX_RUNNING,
	FUNCTION_TX_RUNNING,
	FUNCTION_RX_MAXCOUNT,

	FUNCTION_TX_FINISH,
	FUNCTION_RX_FINISH,

	////////////////////////
	FUNCTION_INTERFACE_ERROR,
	FUNCTION_PARSE_ERROR_ADB,
	NumOf_FUNCTION_RETURN_STATUS
};
#endif

#ifndef BASE_BT_CONFIG
#define BASE_BT_CONFIG
#endif

#define MAX_TXGAIN_TABLE_SIZE   7
#define MAX_TXDAC_TABLE_SIZE    5

#define MP_DEBUG_MESSAGE_DATA_LEN 14
#define MP_FT_VALUE_DATA_LEN 12

enum bt_report_tag {
	REPORT_ALL = 0,
	REPORT_PKT_TX,
	REPORT_CON_TX,
	REPORT_PKT_RX,
	REPORT_TX_GAIN_TABLE,
	REPORT_TX_DAC_TABLE,
	REPORT_THERMAL,
	REPORT_BT_STAGE,
	REPORT_CHIP,
	REPORT_LE_RX,
	REPORT_LE_CONTINUE_TX,
	REPORT_FW_PACKET_TX,
	REPORT_FW_CONTINUE_TX,
	REPORT_FW_PACKET_RX,
	REPORT_FW_LE_CONTINUE_TX,
	REPORT_TX_POWER_INFO,
	REPORT_MP_DEBUG_MESSAGE,
	REPORT_MP_FT_VALUE,
	REPORT_POWER_TRACKING,
};

enum bt_actioncontrol_tag {
	// SOC Operate
	SET_HCI_RESET = 0,                 // 0: Initiates HCI reset for the Bluetooth module.
	TEST_MODE_ENABLE,                  // 1: Enables test mode for the Bluetooth module.
	SET_XTAL,                          // 2: Sets crystal oscillator parameters.
	REPORT_CLEAR,                      // 3: Clears any reported information.
	HOPPING_DWELL_TIME,                // 4: Sets the dwell time for frequency hopping.
	LE_TX_DUT_TEST_CMD,                // 5: Initiates a transmit (TX) duty test for Low Energy (LE).
	LE_RX_DUT_TEST_CMD,                // 6: Initiates a receive (RX) duty test for Low Energy (LE).
	LE_DUT_TEST_END_CMD,               // 7: Signals the end of a Low Energy (LE) DUT test.
	// Calibration power related
	FW_READ_TX_POWER_INFO,             // 8: Reads information about transmit (TX) power.
	SET_ANT_INFO,                      // 9: Sets antenna information.
	TX_POWER_TRACKING,                 // 10: Initiates transmit (TX) power tracking.
	SET_K_TX_CH_PWR,                   // 11: Sets transmit (TX) channel power.
	SET_TX_GAIN_TABLE,                 // 12: Sets the transmit (TX) gain table.
	SET_TX_DAC_TABLE,                  // 13: Sets the transmit (TX) DAC table.
	SET_DEFAULT_TX_GAIN_TABLE,         // 14: Sets the default transmit (TX) gain table.
	SET_DEFAULT_TX_DAC_TABLE,          // 15: Sets the default transmit (TX) DAC table.
	SET_POWER_GAIN_INDEX,              // 16: Sets the power gain index.
	SET_CALI_DBG,                      // 17: Sets the cali debug.
	// BR/EDR Packet TX and RX
	BR_EDR_PACKET_TX_START,            // 18: Initiates BR/EDR packet transmission.
	BR_EDR_PACKET_TX_STOP,             // 19: Stops BR/EDR packet transmission.
	BR_EDR_PACKET_RX_START,            // 20: Initiates BR/EDR packet reception.
	BR_EDR_PACKET_RX_STOP,             // 21: Stops BR/EDR packet reception.
	BR_EDR_CONTINUE_TX_START,          // 22: Initiates continuous BR/EDR packet transmission.
	BR_EDR_CONTINUE_TX_STOP,           // 23: Stops continuous BR/EDR packet transmission.
	// BLE Packet TX and RX
	LE_PACKET_TX_START,                // 24: Initiates Low Energy (LE) packet transmission.
	LE_PACKET_TX_STOP,                 // 25: Stops Low Energy (LE) packet transmission.
	LE_PACKET_RX_START,                // 26: Initiates Low Energy (LE) packet reception.
	LE_PACKET_RX_STOP,                 // 27: Stops Low Energy (LE) packet reception.
	LE_CONTINUE_TX_START,              // 28: Initiates continuous Low Energy (LE) packet transmission.
	LE_CONTINUE_TX_STOP,               // 29: Stops continuous Low Energy (LE) packet transmission.
	SINGLE_CARRIER_START,              // 30: Single carrier send control start.
	SINGLE_CARRIER_STOP,               // 31: Single carrier send control stop.
	BT_ACTION_NUM                      // 32: Number of Bluetooth actions in the enumeration.
};

enum bt_payload_type {
	BT_PAYLOAD_TYPE_PRBS9 = 0,
	BT_PAYLOAD_TYPE_1111_0000,
	BT_PAYLOAD_TYPE_1010,
	BT_PAYLOAD_TYPE_PRBS15,
	BT_PAYLOAD_TYPE_ALL1,
	BT_PAYLOAD_TYPE_ALL0,
	BT_PAYLOAD_TYPE_0000_1111,
	BT_PAYLOAD_TYPE_0101,
	//////////////////////////////////
	BT_PAYLOAD_TYPE_NUM
};

enum bt_pkt_type {
	BT_PKT_DM1 = 0,     // 0: Data medium rate (1 Mbps) packet type
	BT_PKT_DH1,         // 1: Data high rate (1 Mbps) packet type
	BT_PKT_DM3,         // 2: Data medium rate (3 Mbps) packet type
	BT_PKT_DH3,         // 3: Data high rate (3 Mbps) packet type
	BT_PKT_DM5,         // 4: Data medium rate (5.5 Mbps) packet type
	BT_PKT_DH5,         // 5: Data high rate (5.5 Mbps) packet type
	BT_PKT_2DH1,        // 6: 2 slot Data high rate (1 Mbps) packet type
	BT_PKT_3DH1,        // 7: 3 slot Data high rate (1 Mbps) packet type
	BT_PKT_2DH3,        // 8: 2 slot Data high rate (3 Mbps) packet type
	BT_PKT_3DH3,        // 9: 3 slot Data high rate (3 Mbps) packet type
	BT_PKT_2DH5,        // 10: 2 slot Data high rate (5.5 Mbps) packet type
	BT_PKT_3DH5,        // 11: 3 slot Data high rate (5.5 Mbps) packet type
	BT_PKT_HV1,         // 12: HV1 packet type
	BT_PKT_HV2,         // 13: HV2 packet type
	BT_PKT_HV3,         // 14: HV3 packet type
	BT_PKT_EV3,         // 15: EV3 packet type
	BT_PKT_EV4,         // 16: EV4 packet type
	BT_PKT_EV5,         // 17: EV5 packet type
	BT_PKT_2EV3,        // 18: 2 slot EV3 packet type
	BT_PKT_3EV3,        // 19: 3 slot EV3 packet type
	BT_PKT_2EV5,        // 20: 2 slot EV5 packet type
	BT_PKT_3EV5,        // 21: 3 slot EV5 packet type
	BT_PKT_LE,          // 22: Low Energy packet type
	BT_PKT_TYPE_NUM     // 23: Number of packet types
};

enum bt_test_mode {
	BT_DUT_MODE = 0,
	BT_PSEUDO_MODE = 1,

	NUMBEROFBT_TEST_MODE
};

enum bt_le_phy {
	LE_1M_PHY = 1,
	LE_2M_PHY = 2,
	LE_CODED_PHY_S8 = 3,	//125K
	LE_CODED_PHY_S2 = 4,	//500K
};

enum ztop_bt_chip_id_group {
	ZTOP_BT_CHIP_ID_ZT9612 = 0,
	ZTOP_BT_CHIP_ID_UNKNOWCHIP = 0xFF
};

enum {
	SET_INDEX_BT_ADDR = 0,
	SET_INDEX_THERMAL,
	SET_INDEX_TX_POWER_DAC,
	SET_INDEX_XTAL,
	SET_INDEX_USB_VID_PID,
};

#define MAX_USERAWDATA_SIZE       64

struct bt_param_tag {
	int index;

	uint8_t raw_data[MAX_USERAWDATA_SIZE];			//IDX0
	uint8_t param_data[MAX_USERAWDATA_SIZE];
	uint8_t channel_number;							//IDX1
	enum bt_pkt_type packet_type;					//IDX2
	uint8_t tx_gain_index;							//IDX7
	uint8_t tx_gain_value;
	uint16_t tx_packet_count;						//IDX4
	enum bt_payload_type payload_type;				//IDX3
	uint32_t packet_header;
	uint8_t whitening_coeff_value;					//IDX6
	uint8_t tx_dac;
	uint64_t hit_target;							//IDX11

	uint8_t tx_gain_table[MAX_TXGAIN_TABLE_SIZE];
	uint8_t tx_dac_table[MAX_TXDAC_TABLE_SIZE];

	uint8_t hopping_fix_channel;
	uint8_t exe_mode;
	uint8_t phy;		//for Le Enhanced bt 5.0	//IDX16
	uint8_t modulation_index;	//for Le Enhanced bt 5.0
	uint8_t le_test_sel;	// select v1 v2 v3 v4
	uint16_t payload_length;

	uint8_t cali_idx;
	uint8_t cali_step_idx;
};

struct bt_chip_info_tag {
	uint8_t hci_version;
	uint16_t hci_sub_version;
	uint16_t manufactur_id;
	uint8_t lmp_version;
	uint16_t lmp_sub_version;

	uint32_t chip_type;
	uint32_t ver;
	int is_after_patch_code;
};

struct bt_dev_report_tag {
	uint32_t total_tx_bits;
	uint32_t total_tx_counts;

	uint32_t rx_recv_pkt_cnts;
	uint32_t total_rx_bits;
	uint32_t total_rx_counts;
	uint32_t total_rx_error_bits;
	int rx_rssi;
	float ber;
	float cfo;

	uint8_t curr_tx_gain_table[MAX_TXGAIN_TABLE_SIZE];
	uint8_t curr_tx_dac_table[MAX_TXDAC_TABLE_SIZE];

	uint8_t curr_stage;

	struct bt_chip_info_tag* bt_info;
	struct bt_chip_info_tag bt_info_mem;
	uint8_t report_data[MAX_USERAWDATA_SIZE];
};

//
//Device Level::member Funcion
//
struct bt_dev_tag;

//
//      Module
//
#ifndef BT_MODILE_TAG_SYMBOL
#define BT_MODILE_TAG_SYMBOL
#endif
struct bt_mod_tag;


// Table
typedef int (*bt_fp_set_txgaintable)(struct bt_dev_tag* dev, uint8_t* table);
typedef int (*bt_fp_set_tx_dac_table)(struct bt_dev_tag* dev, uint8_t* table);

// HCI Command & Event
typedef int (*bt_fp_send_hci_command_with_event)(struct bt_dev_tag* dev, uint16_t op_code, uint8_t payload_len,
	uint8_t* payload, uint8_t event_type, uint8_t* event, uint32_t* event_len);
typedef int (*bt_fp_recv_anyevent)(struct bt_dev_tag* dev, uint8_t* event);
typedef int (*bt_fp_set_hopping_mode)(struct bt_dev_tag* dev, uint8_t channel, enum bt_pkt_type pkt_type,
	enum bt_payload_type payload_type, uint8_t tx_gain_val, uint8_t whitening_coeff_val,
	uint8_t tx_gain_index, uint8_t tx_dac, uint8_t hopping_fix_channel);
typedef int (*bt_fp_set_hci_reset)(struct bt_dev_tag* dev, int delay_ms);
typedef int (*bt_fp_set_test_mode_enable)(struct bt_dev_tag* dev);
typedef int (*bt_fp_get_stage)(struct bt_dev_tag* dev, uint8_t* stage);
typedef int (*bt_fp_set_set_reset_md_count)(struct bt_dev_tag* dev);
typedef int (*bt_fp_set_power_gain_index)(struct bt_dev_tag* dev, enum bt_pkt_type pkt_type, uint8_t Index);
typedef int (*bt_fp_set_cali_dbg)(struct bt_dev_tag* dev, uint8_t cali_idx, uint8_t cali_step_idx);

// Register Read/Write
typedef int (*bt_fp_set_md_reg_mask_bits)(struct bt_dev_tag* dev, uint8_t Addr, uint8_t Msb, uint8_t Lsb, const uint16_t user_val);
typedef int (*bt_fp_get_md_reg_mask_bits)(struct bt_dev_tag* dev, uint8_t start_addr, uint8_t Msb, uint8_t Lsb, uint16_t* read_val);

// PKT RX
typedef int (*bt_fp_set_pktrx_begin)(struct bt_dev_tag* dev, struct bt_param_tag* param, struct bt_dev_report_tag* report);
typedef int (*bt_fp_set_pktrx_stop)(struct bt_dev_tag* dev, struct bt_param_tag* param, struct bt_dev_report_tag* report);
typedef int (*bt_fp_get_chip_version_info)(struct bt_dev_tag* dev);
typedef int (*bt_fp_start_with_report)(struct bt_dev_tag* device, struct bt_param_tag* param, struct bt_dev_report_tag* report);
typedef int (*bt_fp_stop_with_report)(struct bt_dev_tag* device, struct bt_param_tag* param, struct bt_dev_report_tag* report);
typedef int (*bt_fp_stop_no_report)(struct bt_dev_tag* device);
typedef int (*bt_fp_report)(struct bt_dev_tag* device, struct bt_param_tag* param, struct bt_dev_report_tag* report);
typedef int (*bt_fp_set_byte)(struct bt_dev_tag* device, uint8_t value);
typedef int (*bt_fp_get_byte)(struct bt_dev_tag* device, uint8_t* value);
typedef int (*bt_fp_pbyte_pbyte)(struct bt_dev_tag* device, uint8_t* value1, uint8_t* value2);
typedef int (*bt_fp_int_int_int_int)(struct bt_dev_tag* device, int value1, int value2, int value3, int value4);
typedef int (*bt_fp_efuse_access_function)(struct bt_dev_tag* device, char* p, char* buf_cb);

enum trx_time_tag {
	TRX_TIME_STOP = 0,
	TX_TIME_RUNING,
	RX_TIME_RUNING,

	//////////////
	NUMOFTRXTIME_TAG
};

struct bt_trx_time_tag {
	unsigned long begin_time_clock_cnt;
	unsigned long use_time_clock_cnt;
	unsigned long end_time_clock_cnt;
};

enum efuse_op_type {
	EFUSE_WR = 0,
	EFUSE_RD,
	EFUSE_OP_TYPE_MAX
};

enum efuse_index {
	BT_TSSI,
	BT_POWER_GAIN_SWITCH,
	BT_VCM,
	BT_GAIN,
	BT_EFUSE_INDEX_ERR
};

#define BT_TSSI_BIT_MASK					0x3FF
#define BT_POWER_GAIN_SWITCH_BIT_MASK		0xF
#define BT_VCM_BIT_MASK						0x3
#define BT_GAIN_BIT_MASK					0xFFF

/// Efuse op size no more than 256 bytes are allowed
struct efuse_op {
	uint16_t opcode;
	enum efuse_index index;
	uint8_t len;
	uint8_t data[LEN_128_BYTE];
};

struct bt_dev_tag {
	// Table is base function
	uint8_t tx_gain_table[MAX_TXGAIN_TABLE_SIZE];
	uint8_t tx_dac_table[MAX_TXDAC_TABLE_SIZE];

	struct efuse_op efuse_rw;

	bt_fp_set_txgaintable set_tx_gain_table;
	bt_fp_set_tx_dac_table set_tx_dac_table;

	// Register Read/Write
	bt_fp_set_md_reg_mask_bits SetMdRegMaskBits;
	bt_fp_get_md_reg_mask_bits GetMdRegMaskBits;

	// HCI Command & Event
	bt_fp_send_hci_command_with_event send_hci_command_with_event;
	bt_fp_recv_anyevent recv_any_hci_event;

	// Register Control
	bt_fp_set_power_gain_index set_power_gain_index;
	bt_fp_set_set_reset_md_count set_rest_md_count;
	bt_fp_set_test_mode_enable test_mode_enable;

	bt_fp_get_stage get_stage;

	// Vendor HCI Command Control
	bt_fp_set_hopping_mode set_hopping_mode;
	bt_fp_set_hci_reset set_hci_reset;

	bt_fp_set_cali_dbg set_cali_dbg;

	unsigned long tx_trigger_pkt_cnt;

	struct bt_trx_time_tag trx_time[NUMOFTRXTIME_TAG];
	// LE
	bt_fp_start_with_report le_tx_test_cmd;
	bt_fp_start_with_report le_rx_test_cmd;
	bt_fp_stop_with_report le_test_end_cmd;

	//PKT-RX
	bt_fp_set_pktrx_begin set_pkt_rx_begin;
	bt_fp_set_pktrx_stop set_pkt_rx_stop;

	//interface
	uint8_t intf_type;

	struct base_intf_mod_tag* base_intf;

	struct bt_chip_info_tag* bt_info;
	struct bt_chip_info_tag chip_info_mem;

	bt_fp_get_chip_version_info get_chip_version_info;

	bt_fp_start_with_report br_edr_packet_tx_start;
	bt_fp_stop_no_report br_edr_packet_tx_stop;
	bt_fp_report fw_pkt_tx_report;

	bt_fp_start_with_report le_packet_tx_start;
	bt_fp_stop_no_report le_packet_tx_stop;
	bt_fp_report le_PacketTxReport;

	bt_fp_start_with_report br_edr_packet_rx_start;
	bt_fp_stop_with_report br_edr_packet_rx_stop;
	bt_fp_report fw_pkt_rx_report;

	bt_fp_start_with_report br_edr_cont_tx_start;
	bt_fp_stop_no_report br_edr_cont_tx_stop;
	bt_fp_report fw_cont_tx_report;

	bt_fp_report read_tx_power_info;

	bt_fp_report mp_debug_message_report;
	bt_fp_report mp_ft_value_report;
	bt_fp_set_byte set_ant_info;
	bt_fp_pbyte_pbyte tx_power_tracking;
	bt_fp_int_int_int_int set_k_tx_ch_pwr;

	/* signal carrier */
	bt_fp_start_with_report signal_carrier_start;
	bt_fp_stop_with_report signal_carrier_stop;
};

typedef int (*bt_mod_fp_updata_parameter)(struct bt_mod_tag* module, struct bt_param_tag* param);
typedef int (*bt_mod_fp_action_controlexcute)(struct bt_mod_tag* module);

//-->HCI Command & Event
typedef int (*bt_mod_fp_send_hci_command_with_event)(struct bt_mod_tag* module, uint16_t op_code, uint8_t payload_len,
	uint8_t* payload, uint8_t event_type, uint8_t* event, uint32_t* event_len);
typedef int (*bt_mod_fp_recv_anyevent)(struct bt_mod_tag* module, uint8_t* event);

//-->Register Read/Write
typedef int (*bt_mod_fp_set_reg_mask_bits)(struct bt_mod_tag* module, uint8_t Type, uint8_t Page,
	uint16_t Addr, uint8_t Msb, uint8_t Lsb, uint16_t user_val);
typedef int (*bt_mod_fp_get_reg_mask_bits)(struct bt_mod_tag* module, uint8_t Type, uint8_t Page,
	uint16_t Addr, uint8_t Msb, uint8_t Lsb, uint16_t* user_value);

//------------------------------------------------------------------------------------------------------------------

struct bt_mod_tag {
	struct bt_param_tag* p_bt_param;
	struct bt_dev_tag* dev;
	struct bt_dev_report_tag* p_report;

	struct bt_param_tag base_bt_param_memory;
	struct bt_dev_tag base_bt_device_memory;
	struct bt_dev_report_tag base_module_bt_report_memory;

	//Module Function
	bt_mod_fp_updata_parameter up_data_parameter;
	bt_mod_fp_action_controlexcute action_control_excute;

	//register read/write and hci command
	bt_mod_fp_set_reg_mask_bits set_reg_mask_bits;
	bt_mod_fp_get_reg_mask_bits get_reg_mask_bits;

	//-->HCI Command & Event
	bt_mod_fp_send_hci_command_with_event send_hci_command_with_event;
	bt_mod_fp_recv_anyevent recv_any_hci_event;

	struct base_intf_mod_tag* base_intf;
};

//#define TRUE  1
//#define FALSE 0

//  Define UART HCI Packet Indicator
#define IF_UART_CMD     0x01
#define IF_UART_ACL     0x02
#define IF_UART_SCO     0x03
#define IF_UART_EVT     0x04

//  Define HCI IO
#define HCIIO_EFUSE         0x00
#define HCIIO_BTRFREG       0x01
#define HCIIO_BTMODEMREG    0x02
#define HCIIO_BTCMD         0x03
#define HCIIO_BTEVT         0x04
#define HCIIO_BTACLIN       0x05
#define HCIIO_BTACLOUT      0x06
#define HCIIO_BTSCOIN       0x07
#define HCIIO_BTSCOOUT      0x08
#define HCIIO_PATCHCODE     0x09
#define HCIIO_UART_H5       0x0A

//Define BTHCI Debug mode
#define BTHCI_DEBUG         1

enum bt_hci_event_field {
	EVT_CODE = 0,
	EVT_PARA_LEN,
	EVT_HCI_CMD_NUM,
	EVT_CMD_OPCODE_0,
	EVT_CMD_OPCODE_1,
	EVT_STATUS,
	EVT_BYTE0,
	EVT_BYTE1,
	EVT_BYTE2,
	EVT_BYTE3,
};

//member function
int bt_default_set_md_reg_mask_bits(struct bt_dev_tag* dev, uint8_t addr, uint8_t msb, uint8_t lsb, uint16_t user_val);
int bt_default_get_md_reg_mask_bits(struct bt_dev_tag* dev, uint8_t addr, uint8_t msb, uint8_t lsb, uint16_t* user_value);
int bt_default_get_rf_reg_mask_bits(struct bt_dev_tag* dev, uint8_t addr, uint8_t msb, uint8_t lsb, uint16_t* user_value);
int bt_default_set_rf_reg_mask_bits(struct bt_dev_tag* dev, uint8_t addr, uint8_t msb, uint8_t lsb, uint16_t user_val);
int bt_default_get_bytes(struct bt_dev_tag* dev, uint8_t addr, uint32_t* read_val, uint8_t* event_code, uint32_t* event_code_len);
int bt_default_set_bytes(struct bt_dev_tag* dev, uint8_t addr, uint32_t writing_val, uint8_t* event_code, uint32_t* event_code_len);
int bt_default_set_sys_reg_mask_bits(struct bt_dev_tag* dev, uint16_t addr, uint8_t msb, uint8_t lsb, uint16_t user_val);
int bt_default_get_sys_reg_mask_bits(struct bt_dev_tag* dev, uint16_t addr, uint8_t msb, uint8_t lsb, uint16_t* user_value);
int bt_default_recv_any_hci_event(struct bt_dev_tag* dev, uint8_t* event);
int bt_default_send_hci_command_with_event(struct bt_dev_tag* dev, uint16_t op_code, uint8_t payload_len, uint8_t* payload,
	uint8_t event_type, uint8_t* event, uint32_t* event_len);

#endif

