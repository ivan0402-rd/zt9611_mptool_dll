#include "zt_btusb.h"
#include "zt_types.h"
#include "zt_bt_hci_def.h"
#include "ztop_mp.h"
////#include "zt_debug.h"

#include "zt_bt_mp_base.h"


enum bluetooth_test_stage {
    BT_STAGE_IDLE = 0,
    BT_STAGE_READY,

    BT_STAGE_BLE_TX,
    BT_STAGE_BLE_RX,
    
    BT_STAGE_BT_TX_START,
    BT_STAGE_BT_RX_START,

    BT_STAGE_NUM
};

enum bluetooth_test_stage g_bt_stage = BT_STAGE_IDLE;


/* ======================== bt_mp_api.c ==================================*/
/*
EXTERN
*/
struct bt_param_tag g_bt_param_tag;


//#define DEFAULT_HIT_ADDRESS                 0x0000009E8B33
#define DEFAULT_HIT_ADDRESS                 0xB40418C6967E
#define DEFAULT_CH_NUM                      0
#define DEFAULT_PKT_TYPE                    BT_PKT_DM1
#define DEFAULT_PAYLOAD_TYPE                BT_PAYLOAD_TYPE_ALL0
#define DEFAULT_PAYLOAD_LENGTH              0
#define DEFAULT_PKT_COUNT                   0
#define DEFAULT_TX_GAIN_VALUE               0xCE
#define DEFAULT_WHITE_COEFF_VALUE           0x7F

#define DEFAULT_TX_GAIN_INDEX               0x06
#define DEFAULT_TEST_MODE                   BT_PSEUDO_MODE
#define DEFAULT_TX_DAC                      0x13
#define DEFAULT_PKT_HEADER                  0x1234
#define DEFAULT_HOPPING_CH_NUM              0
#define DEFAULT_MULTI_RX_ENABLE             0

static void build_bt_param(struct bt_param_tag* p_bt_param)
{
    p_bt_param->raw_data[0] = 0;
    p_bt_param->channel_number = DEFAULT_CH_NUM;
    p_bt_param->packet_type = DEFAULT_PKT_TYPE;
    p_bt_param->payload_type = DEFAULT_PAYLOAD_TYPE;
    p_bt_param->tx_packet_count = DEFAULT_PKT_COUNT;
    p_bt_param->tx_gain_value = DEFAULT_TX_GAIN_VALUE;
    p_bt_param->whitening_coeff_value = DEFAULT_WHITE_COEFF_VALUE;
    p_bt_param->tx_gain_index = DEFAULT_TX_GAIN_INDEX;
    p_bt_param->tx_dac = DEFAULT_TX_DAC;
    p_bt_param->packet_header = DEFAULT_PKT_HEADER;
    p_bt_param->hopping_fix_channel = DEFAULT_HOPPING_CH_NUM;
    p_bt_param->hit_target = DEFAULT_HIT_ADDRESS;
    p_bt_param->payload_length = 0xff;// DEFAULT_PAYLOAD_LENGTH;

    p_bt_param->le_test_sel = 0;

    p_bt_param->param_data[0] = 0xff;

    return 0;

}



/* ======================== bt_mp_device_base.c ==================================*/

#if 1
//exec 0
int bt_device_set_hci_reset(void* handle, uint32_t delay_ms)
{
    unsigned char payload_buf[LEN_11_BYTE];
    unsigned char event_buf[HCI_EVT_LEN_MAX];
    uint32_t event_len = 0;
    int ret;

    //Send standard hci reset command
    ret = zt_btusb_send_hci_cmd_with_event(handle, HCI_RESET, payload_buf, LEN_0_BYTE,
        HCI_COMMAND_COMPLETE_EVENT, event_buf, &event_len);
    if (ret != BT_FUNCTION_SUCCESS)
        return FUNCTION_ERROR;

    if (event_buf[HCI_EVT_CMD_CMPL_STATUS_RET_BYTE] != 0x00)
        return FUNCTION_ERROR;

    //reset param
    build_bt_param(&g_bt_param_tag);
    g_bt_stage = BT_STAGE_READY;

    return ret;
}
#endif
/*
    LE
*/

//exec 5
int bt_device_le_tx_test_cmd(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{

    uint8_t payload[HCI_CMD_LEN_MAX];
    uint8_t event[HCI_EVT_LEN_MAX];
    uint32_t event_len = 0;
    uint8_t tx_gain_index;
    uint8_t send_len = 0;
    uint16_t opcode;

    if (param->channel_number > 39 || param->param_data[0] > 255 || param->payload_type > 7) {
        goto exit;
    }

    tx_gain_index = param->tx_gain_index;

    //opcode=0xfcb1 , length = 0x2 , data[0]:index , data[1]:target rate , 0x0:1M , 0x1:2M , 0x2:3M , 0x3:LE
    //Return event , data[0] = target_rate , data[1]:target rate tx power index , data[2]:target rate tx power value
    payload[0] = tx_gain_index;
    payload[1] = 0x3;	//LE

    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_VSC_LE_TX_TEST, payload, LEN_2_BYTE, HCI_COMMAND_COMPLETE_EVENT, event, &event_len) !=
        BT_FUNCTION_SUCCESS)
        goto exit;

    //syslog_info("bt_device_le_tx_test_cmd : Tx Gain Index = %d, LE ; target rate = %dM, tx power index = %d(0x%x)",
    //    tx_gain_index, event[EVT_BYTE0] + 1, event[EVT_BYTE1], event[EVT_BYTE2]);

    printf("LE_TEST_TX_v%d:\n", (param->le_test_sel + 1));
    switch (param->le_test_sel) {
    case 3: // V4 adapter TODO
        printf("LE_TEST_TX_v4 adapter TODO\n");
        return BT_FUNCTION_SUCCESS;
    case 2: // V3 adapter TODO
        printf("LE_TEST_TX_v3 adapter TODO\n");
        return BT_FUNCTION_SUCCESS;
    case 1:
        payload[3] = (uint8_t)param->phy;
        send_len++;
    default: // param->le_test_sel default value: 0
        payload[0] = param->channel_number;	//channel : 0~39
        payload[1] = param->param_data[0];	//Length_Of_Test_Data : 0x00~0x25
        payload[2] = (uint8_t)param->payload_type;	//Packet_Payload
        send_len += 3;
        break;
    }

    printf("    Channel %d\n", payload[0]);
    printf("    Data length %d\n", payload[1]);
    printf("    Pkt Payload %d\n", payload[2]);
    if (param->le_test_sel > 0) {
        printf("    Phy %d\n", payload[3]);
    }

    /* V3&V4, currently not adapter */
    opcode = ((param->le_test_sel == 3) ? 0x207B :
        ((param->le_test_sel == 2) ? HCI_LE_ENHANCED_CTE_TRANSMITTER_TEST :
            ((param->le_test_sel == 1) ? HCI_BLE_ENH_TRANSMITTER_TEST :
                (HCI_BLE_TRANSMITTER_TEST))));


    if (zt_btusb_send_hci_cmd_with_event(handle, opcode, payload, send_len, HCI_COMMAND_COMPLETE_EVENT, event, &event_len) != BT_FUNCTION_SUCCESS) {
        goto exit;
    }
    if (event[5] != 0x00) {
        goto exit;
    }

    g_bt_stage = BT_STAGE_BLE_TX;

    return BT_FUNCTION_SUCCESS;

exit:
    //    syslog_err("bt_device_le_tx_test_cmd: ERROR");
    printf("bt_device_le_tx_test_cmd: ERROR\n");
    return FUNCTION_ERROR;

}

//exec 6
int bt_device_le_rx_test_cmd(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{

    uint8_t payload[HCI_CMD_LEN_MAX];
    uint8_t event[HCI_EVT_LEN_MAX];
    uint32_t event_len = 0;
    uint8_t send_len = 0;
    uint16_t opcode;

    report->total_rx_counts = 0;

    if (param->channel_number > 39) {
        printf("bt_device_le_rx_test_cmd: Channel error %d\n", payload[0]);
        goto exit;
    }

    printf("LE_TEST_RX_v%d:\n", (param->le_test_sel + 1));
    switch (param->le_test_sel) {
    case 3:
        printf("LE_TEST_RX_v4 don't support at now");
        goto exit;
    case 2: // V3 adapter TODO
        printf("LE_TEST_RX_v3 adapter TODO");
        return BT_FUNCTION_SUCCESS;
    case 1: // V2
        payload[1] = (uint8_t)param->phy;
        payload[2] = (uint8_t)param->modulation_index;
        send_len += 2;
    default: // param->le_test_sel default value: 0
        payload[0] = param->channel_number;	//channel : 0~39
        printf("channel = %d\n", param->channel_number);
        send_len++;
        break;
    }

    /* V3, currently not adapter */
    opcode = ((param->le_test_sel == 2) ? HCI_LE_ENHANCED_CTE_RECEIVER_TEST :
        ((param->le_test_sel == 1) ? HCI_BLE_ENH_RECEIVER_TEST :
            (HCI_BLE_RECEIVER_TEST)));
    printf("opcode === %d\n", opcode);
    if (zt_btusb_send_hci_cmd_with_event(handle, opcode, payload, send_len, HCI_COMMAND_COMPLETE_EVENT, event, &event_len) != BT_FUNCTION_SUCCESS) {
        goto exit;
    }
    if (event[5] != 0x00) {
        goto exit;
    }

    printf("bt_device_le_rx_test_cmd\n");
    g_bt_stage = BT_STAGE_BLE_RX;

    return BT_FUNCTION_SUCCESS;

exit:
    printf("bt_device_le_rx_test_cmd: ERROR\n");
    return FUNCTION_ERROR;
}

//exec 7
int bt_device_le_test_end_cmd(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{

    uint8_t payload_buf[HCI_CMD_LEN_MAX];
    uint8_t event[HCI_EVT_LEN_MAX];
    uint32_t event_len = 0;

    report->total_rx_counts = 0;

    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_BLE_TEST_END, payload_buf, LEN_0_BYTE, HCI_COMMAND_COMPLETE_EVENT, event, &event_len))
        goto error;

    // Rx: Number_Of_Packets
    report->total_rx_counts = (unsigned long)((event[EVT_BYTE1] << 8) + event[EVT_BYTE0]);

    printf("bt_device_le_test_end_cmd, report->total_rx_counts = %d\n", report->total_rx_counts);
    g_bt_stage = BT_STAGE_READY;

    return BT_FUNCTION_SUCCESS;

error:
    printf("bt_device_le_test_end_cmd: ERROR\n");
    return FUNCTION_ERROR;
}


/*
    BT
*/

#define BYTE_SHIFT 8
#define BT_DEVICE_PKT_TRANS_DIR_RX    0x00
#define BT_DEVICE_PKT_TRANS_DIR_TX    0x01

static unsigned int g_arrary_payload_len[BT_PKT_TYPE_NUM] = {
    136,    // BT_PKT_DM1
    216,    // BT_PKT_DH1
    968,    // BT_PKT_DM3
    1464,   // BT_PKT_DH3
    1792,   // BT_PKT_DM5
    2712,   // BT_PKT_DH5
    432,    // BT_PKT_2DH1
    664,    // BT_PKT_3DH1
    2936,   // BT_PKT_2DH3
    4416,   // BT_PKT_3DH3
    5432,   // BT_PKT_2DH5
    8168,   // BT_PKT_3DH5
    80,     // BT_PKT_HV1
    160,    // BT_PKT_HV2
    240,    // BT_PKT_HV3
    240,    // BT_PKT_EV3
    960,    // BT_PKT_EV4
    1440,   // BT_PKT_EV5
    480,    // BT_PKT_2EV3
    720,    // BT_PKT_3EV3
    2880,   // BT_PKT_2EV5
    4320,   // BT_PKT_3EV5
    312     // BT_PKT_LE
};

static int packet_tx_start(void* handle, struct bt_param_tag* params, struct bt_dev_report_tag* report)
{

 //   struct bt_trx_time_tag* tx_time;
    unsigned long clk_time;
    uint32_t event_len;

    unsigned char data_buf[LEN_512_BYTE];
    unsigned char event_buf[LEN_512_BYTE];

 //   tx_time = &dev->trx_time[TX_TIME_RUNING];

    printf(" +bt_device_fw_packet_tx_start\n");
    //printf("tx count ======= %d\n", params->tx_packet_count);
    //syslog_info(" channel_number = 0x%x", param->channel_number);
    //syslog_info(" packet_type = 0x%x", param->packet_type);
    //syslog_info(" tx_gain_index = 0x%x", param->tx_gain_index);
    //syslog_info(" tx_gain_value = 0x%x", param->tx_gain_value);
    //syslog_info(" tx_packet_count = 0x%x", param->tx_packet_count);
    //syslog_info(" payload_type = 0x%x", param->payload_type);
    //syslog_info(" packet_header = 0x%x", param->packet_header);
    //syslog_info(" whitening_coeff_value = 0x%x", param->whitening_coeff_value);
    //printf(" hit_target = 0x%llx\n", params->hit_target);
    //syslog_info(" payload_length = 0x%x", param->payload_length);

    data_buf[0] = (unsigned char)(params->hit_target & 0xFF);	//bt addr 6 bytes
    data_buf[1] = (unsigned char)((params->hit_target >> (BYTE_SHIFT * 1)) & 0xFF);	//bt addr
    data_buf[2] = (unsigned char)((params->hit_target >> (BYTE_SHIFT * 2)) & 0xFF);	//bt addr
    data_buf[3] = (unsigned char)((params->hit_target >> (BYTE_SHIFT * 3)) & 0xFF);	//bt addr
    data_buf[4] = (unsigned char)((params->hit_target >> (BYTE_SHIFT * 4)) & 0xFF);	//bt addr
    data_buf[5] = (unsigned char)((params->hit_target >> (BYTE_SHIFT * 5)) & 0xFF);	//bt addr

    data_buf[6] = (unsigned char)(params->payload_type);	//payload_pattern
    data_buf[7] = 0x01;	//tx_interval
    data_buf[8] = (unsigned char)(params->tx_gain_index);	//tx_power_index

    if (params->whitening_coeff_value >= BIT_7_MASK) {
        data_buf[9] = 0x00;	//is_whiten
        data_buf[10] = params->whitening_coeff_value;
    }
    else {
        data_buf[9] = 0x01;	//is_whiten
        data_buf[10] = params->whitening_coeff_value;	//whiten_coeff
    }

    data_buf[11] = (unsigned char)(params->channel_number);	//rf_channel
    data_buf[12] = (unsigned char)(params->packet_type);	//packet_type
    data_buf[13] = 0x01;	//multirx_enable
    data_buf[14] = 0x01;	//is_pseudo_outer_mode
    data_buf[15] = BT_DEVICE_PKT_TRANS_DIR_TX;	//is_pkt_tx

    data_buf[16] = (unsigned char)(params->packet_header & 0xFF);	//payload_header 4 bytes
    data_buf[17] = (unsigned char)((params->packet_header >> (BYTE_SHIFT * 1)) & 0xFF);	//payload_header
    data_buf[18] = (unsigned char)((params->packet_header >> (BYTE_SHIFT * 2)) & 0xFF);	//payload_header
    data_buf[19] = (unsigned char)((params->packet_header >> (BYTE_SHIFT * 3)) & 0xFF);	//payload_header

    data_buf[20] = (unsigned char)(params->tx_packet_count & 0xFF);	//tx_packet_count 4 bytes
    data_buf[21] = (unsigned char)((params->tx_packet_count >> (BYTE_SHIFT * 1)) & 0xFF);	//tx_packet_count
    data_buf[22] = (unsigned char)((params->tx_packet_count >> (BYTE_SHIFT * 2)) & 0xFF);	//tx_packet_count
    data_buf[23] = (unsigned char)((params->tx_packet_count >> (BYTE_SHIFT * 3)) & 0xFF);	//tx_packet_count
    
    data_buf[24] = (unsigned char)(g_arrary_payload_len[params->packet_type] & 0xFF);	//payload_length 2 bytes
    data_buf[25] = (unsigned char)((g_arrary_payload_len[params->packet_type] >> BYTE_SHIFT) & 0xFF);	//payload_length
    /* update payload length if user define */
    if (params->payload_length) {
        data_buf[24] = (unsigned char)(params->payload_length & 0xFF);	//payload_length 2 bytes
        data_buf[25] = (unsigned char)((params->payload_length >> BYTE_SHIFT) & 0xFF);	//payload_length
    }

    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_VSC_PACKET_TX_EN_CONFIG, data_buf, LEN_26_BYTE,
        HCI_COMMAND_COMPLETE_EVENT, event_buf, &event_len))
        goto error;

    //get begin clock
    //tx_time->begin_time_clock_cnt = 0;
    //tx_time->use_time_clock_cnt = 0;
    //tx_time->end_time_clock_cnt = 0;

    //if (bt_device_get_bt_clock_time(dev, &clk_time) == BT_FUNCTION_SUCCESS) {
    //    tx_time->begin_time_clock_cnt = clk_time;
    //}


    printf(" -bt_device_fw_packet_tx_start\n");

    g_bt_stage = BT_STAGE_BT_TX_START;

    return BT_FUNCTION_SUCCESS;

error:
    printf(" -bt_device_fw_packet_tx_start : ERROR\n");

    return FUNCTION_ERROR;
}

static int packet_tx_stop(void* handle)
{
    unsigned char data_buf[LEN_512_BYTE];
    unsigned char event_buf[LEN_512_BYTE];
    uint32_t event_len;

    printf(" +bt_device_fw_packet_tx_stop\n");

    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_VSC_PACKET_TX_STOP, data_buf, LEN_0_BYTE, HCI_COMMAND_COMPLETE_EVENT, event_buf, &event_len))
        goto error;

    printf(" -bt_device_fw_packet_tx_stop\n");
    g_bt_stage = BT_STAGE_READY;

    return BT_FUNCTION_SUCCESS;

error:
    printf(" -bt_device_fw_packet_tx_stop : ERROR\n");
    return FUNCTION_ERROR;
}

int bt_device_br_edr_packet_tx_start(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{
    return packet_tx_start(handle, param, report);
}

int bt_device_br_edr_packet_tx_stop(void* handle)
{
    return packet_tx_stop(handle);
}

//exec 20
int bt_device_br_edr_packet_rx_start(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{
    unsigned char data_buf[LEN_512_BYTE];
    unsigned char event_buf[LEN_512_BYTE];
    uint32_t event_len;

    //param->packet_type = 0x8;
    //param->whitening_coeff_value = 0xff;
    //param->payload_type = 0x0;
    //param->hit_target = 0xb40418c6967e;

    printf(" +bt_device_fw_packet_rx_start\n");
    //printf(" channel_number = 0x%x\n", param->channel_number);
    //printf(" packet_type = 0x%x\n", param->packet_type);
    //printf(" tx_gain_index = 0x%x\n", param->tx_gain_index);
    //printf(" tx_gain_value = 0x%x\n", param->tx_gain_value);
    //printf(" tx_packet_count = 0x%x\n", param->tx_packet_count);
    //printf(" payload_type = 0x%x\n", param->payload_type);
    //printf(" packet_header = 0x%x\n", param->packet_header);
    //printf(" whitening_coeff_value = 0x%x\n", param->whitening_coeff_value);
    printf(" hit_target = 0x%llx\n", param->hit_target);

    data_buf[0] = (unsigned char)(param->hit_target & 0xff);	//bt addr 6 bytes
    data_buf[1] = (unsigned char)((param->hit_target >> (BYTE_SHIFT * 1)) & 0xff);	//bt addr
    data_buf[2] = (unsigned char)((param->hit_target >> (BYTE_SHIFT * 2)) & 0xff);	//bt addr
    data_buf[3] = (unsigned char)((param->hit_target >> (BYTE_SHIFT * 3)) & 0xff);	//bt addr
    data_buf[4] = (unsigned char)((param->hit_target >> (BYTE_SHIFT * 4)) & 0xff);	//bt addr
    data_buf[5] = (unsigned char)((param->hit_target >> (BYTE_SHIFT * 5)) & 0xff);	//bt addr

    data_buf[6] = (unsigned char)(param->payload_type);	//payload_pattern
    data_buf[7] = 0x01;	//tx_interval
    data_buf[8] = (unsigned char)(param->tx_gain_index);	//tx_power_index

    if (param->whitening_coeff_value >= BIT_7_MASK) {
        data_buf[9] = 0x00;	//is_whiten
        data_buf[10] = param->whitening_coeff_value;
    }
    else {
        data_buf[9] = 0x01;	//is_whiten
        data_buf[10] = param->whitening_coeff_value;	//whiten_coeff
    }

    data_buf[11] = (unsigned char)(param->channel_number);	//rf_channel
    data_buf[12] = (unsigned char)(param->packet_type);	//packet_type
    data_buf[13] = 0x01;	//multirx_enable
    data_buf[14] = 0x01;	//is_pseudo_outer_mode
    data_buf[15] = BT_DEVICE_PKT_TRANS_DIR_RX;	//is_pkt_rx

    data_buf[16] = (unsigned char)(param->packet_header & 0xff);	//payload_header 4 bytes
    data_buf[17] = (unsigned char)((param->packet_header >> (BYTE_SHIFT * 1)) & 0xff);	//payload_header
    data_buf[18] = (unsigned char)((param->packet_header >> (BYTE_SHIFT * 2)) & 0xff);	//payload_header
    data_buf[19] = (unsigned char)((param->packet_header >> (BYTE_SHIFT * 3)) & 0xff);	//payload_header

    data_buf[20] = (unsigned char)(param->tx_packet_count & 0xff);	//tx_packet_count 4 bytes
    data_buf[21] = (unsigned char)((param->tx_packet_count >> (BYTE_SHIFT * 1)) & 0xff);	//tx_packet_count
    data_buf[22] = (unsigned char)((param->tx_packet_count >> (BYTE_SHIFT * 2)) & 0xff);	//tx_packet_count
    data_buf[23] = (unsigned char)((param->tx_packet_count >> (BYTE_SHIFT * 3)) & 0xff);	//tx_packet_count

    data_buf[24] = (unsigned char)(g_arrary_payload_len[param->packet_type] & 0xff);	//payload_length 2 bytes
    data_buf[25] = (unsigned char)((g_arrary_payload_len[param->packet_type] >> BYTE_SHIFT) & 0xff);	//payload_length



    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_VSC_PACKET_RX_EN_CONFIG, data_buf, LEN_26_BYTE, HCI_COMMAND_COMPLETE_EVENT, event_buf, &event_len))
        goto error;

    printf(" -bt_device_fw_packet_rx_start\n");
    g_bt_stage = BT_STAGE_BT_RX_START;
    return BT_FUNCTION_SUCCESS;

error:
    printf(" -bt_device_fw_packet_rx_start : ERROR\n");
    return FUNCTION_ERROR;
}

//exec 21
int bt_device_br_edr_packet_rx_stop(void* handle, struct bt_param_tag* param, struct bt_dev_report_tag* report)
{

    unsigned char payload[LEN_512_BYTE];
    unsigned char event[LEN_512_BYTE];
    uint32_t evt_len;

    printf(" +bt_device_fw_packet_rx_stop\n");

    if (zt_btusb_send_hci_cmd_with_event(handle, HCI_VSC_PACKET_RX_STOP, payload, LEN_0_BYTE, HCI_COMMAND_COMPLETE_EVENT, event, &evt_len))
        goto error;

    report->total_rx_counts = (unsigned long)((event[EVT_BYTE1] << 8) + event[EVT_BYTE0]);
    printf(" -bt_device_fw_packet_rx_stop, report->total_rx_counts = %d\n", report->total_rx_counts);

    g_bt_stage = BT_STAGE_READY;

    return BT_FUNCTION_SUCCESS;

error:
    printf(" -bt_device_fw_packet_rx_stop : ERROR\n");

    return FUNCTION_ERROR;
}



/*
Global Function
*/
ZT_DLL_EXPORT int zt_mp_btcore_set_hci_reset(void* handle)
{
    return bt_device_set_hci_reset(handle, 700);

}

/*****************/

//for user test

/*****************/
//BLE TX
ZT_DLL_EXPORT int zt_mp_btcore_ble_tx(void* handle)
{
    struct bt_dev_report_tag report;
    if (g_bt_stage != BT_STAGE_READY)
        return -1;

    return bt_device_le_tx_test_cmd(handle, &g_bt_param_tag, &report);
}
//BLE RX
ZT_DLL_EXPORT int zt_mp_btcore_ble_rx(void* handle)
{
    int ret;
    struct bt_dev_report_tag report;

    if (g_bt_stage != BT_STAGE_READY)
        return -1;

    ret = bt_device_le_rx_test_cmd(handle, &g_bt_param_tag, &report);

    return ret;
}
//BLE STOP
ZT_DLL_EXPORT int zt_mp_btcore_ble_stop(void* handle, uint32_t* rx_count)
{
    int ret;
    struct bt_dev_report_tag report;

    if ((g_bt_stage != BT_STAGE_BLE_TX) && (g_bt_stage != BT_STAGE_BLE_RX))
        return -1;

    ret = bt_device_le_test_end_cmd(handle, &g_bt_param_tag, &report);
    
    if (rx_count != NULL)
        *rx_count = report.total_rx_counts;

    return ret;
}
//BT TX START
ZT_DLL_EXPORT int zt_mp_btcore_bt_tx_start(void* handle)
{
    struct bt_dev_report_tag report;

    if (g_bt_stage != BT_STAGE_READY)
        return -1;

    return bt_device_br_edr_packet_tx_start(handle, &g_bt_param_tag, &report);
}
//BT TX STOP
ZT_DLL_EXPORT int zt_mp_btcore_bt_tx_stop(void* handle)
{
    if (g_bt_stage != BT_STAGE_BT_TX_START)
        return -1;
    return bt_device_br_edr_packet_tx_stop(handle);
}
//BT RX START
ZT_DLL_EXPORT int zt_mp_btcore_bt_rx_start(void* handle)
{
    struct bt_dev_report_tag report;

    if (g_bt_stage != BT_STAGE_READY)
        return -1;

    return bt_device_br_edr_packet_rx_start(handle, &g_bt_param_tag, &report);
}
//BT RX STOP
ZT_DLL_EXPORT int zt_mp_btcore_bt_rx_stop(void* handle, uint32_t* rx_count)
{
    int ret;
    struct bt_dev_report_tag report;
    if (g_bt_stage != BT_STAGE_BT_RX_START)
        return -1;

    ret = bt_device_br_edr_packet_rx_stop(handle, &g_bt_param_tag, &report);

    if (rx_count != NULL)
        *rx_count = report.total_rx_counts;

    return ret;
}
////////////////////////////

//BT SET Channel (1)
ZT_DLL_EXPORT int zt_mp_btcore_set_channel(void* handle, uint8_t channel)
{
    if (channel < 0 || channel >78)
        return -2;

    g_bt_param_tag.channel_number = channel;
    return 0;
}
//BT SET Packet Type (2)
ZT_DLL_EXPORT int zt_mp_btcore_set_packet_type(void* handle, uint8_t packet_type)
{
    if (packet_type < 0 || packet_type > 21)
        return -2;

    g_bt_param_tag.packet_type = packet_type;
    return 0;
}
//BT SET Payload Type (3)
ZT_DLL_EXPORT int zt_mp_btcore_set_payload_type(void* handle, uint8_t payload_type)
{
    if (payload_type < 0 || payload_type > 7)
        return -2;

    g_bt_param_tag.payload_type = payload_type;
    return 0;
}
//BT SET TX Packet Count (4)
ZT_DLL_EXPORT int zt_mp_btcore_set_tx_packet_count(void* handle, uint16_t tx_packet_count)
{
    if (tx_packet_count < 0 || tx_packet_count > 0x3FFF)
        return -2;

    g_bt_param_tag.tx_packet_count = tx_packet_count;
    return 0;
}
//BT SET TX Power Index (6)
ZT_DLL_EXPORT int zt_mp_btcore_set_whiten_coeff(void* handle, uint8_t coeff)
{
    g_bt_param_tag.whitening_coeff_value = coeff;
    return 0;
}
//BT SET TX Power Index (7)
ZT_DLL_EXPORT int zt_mp_btcore_set_tx_gain_index(void* handle, int8_t index)
{
    if (index < -127 || index > 20)
        return -2;

    g_bt_param_tag.tx_gain_index = index;
    return 0;
}
//BT SET Address (11)
ZT_DLL_EXPORT int zt_mp_btcore_set_address(void* handle, uint64_t address)
{
    g_bt_param_tag.hit_target = address;
    return 0;
}
//BT SET RATE (16)
ZT_DLL_EXPORT int zt_mp_btcore_set_rate(void* handle, uint8_t rate)
{
    if (rate > 4)
        return -2;

    g_bt_param_tag.phy = rate;
    if (rate > 1)
        g_bt_param_tag.le_test_sel = 1;
    else
        g_bt_param_tag.le_test_sel = 0;
    return 0;
}
