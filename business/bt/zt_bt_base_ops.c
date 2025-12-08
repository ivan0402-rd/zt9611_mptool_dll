#include "zt_btusb.h"
#include "zt_errorno.h"
#include "zt_types.h"
#include "zt_hif.h"
#include "zt_bt_hci_def.h"
#include "ztop_mp.h"
#include "zt_log.h"

/**
 * [7:4]: reg operation target
 * 0
: SOC reg access
 * 1: RF reg access
 * 2: BLE reg access
 * 3~7: reserved
 *
 * [3:1]: reserved
 *
 * [0:0]:
 * 0: write
 * 1: read
 */
enum reg_op_target {
    SOC_REG = 0,
    RF_REG,
    BLE_REG,
    TARGET_REG_MAX = 8
};

enum reg_op_type {
    REG_WR = 0,
    REG_RD
};

// Private variables related to register access.
struct parse_reg_priv {
    uint32_t address;
    uint32_t value;
    uint8_t addr_len;
};

struct parse_cmd {
    uint16_t opcode;
    uint8_t param_len;
    uint8_t *param_buf;
    struct parse_reg_priv reg_priv;
};

#define ZT_BTMP_SOC_RW_ADDR_LEN     4


#define REG_OP_TARGET               (BIT_4_MASK | BIT_5_MASK | BIT_6_MASK | BIT_7_MASK)
#define REG_OP_TARGET_OFFSET        4
#define REG_OP_TYPE                 (BIT_0_MASK)
#define REG_OP_TYPE_OFFSET          0
#define get_value_by_shifting_right(value, pos)         ((value) >> (pos))
#define get_value_by_shifting_left(value, pos)          ((value) << (pos))

#define ZT_BTMP_SOC_WRITE_REG_TYPE      (0x00)
#define ZT_BTMP_SOC_READ_REG_TYPE       (0x01)
#define ZT_BTMP_RF_WRITE_REG_TYPE       (0x10)
#define ZT_BTMP_RF_READ_REG_TYPE        (0x11)
#define ZT_BTMP_BLE_WRITE_REG_TYPE      (0x20)
#define ZT_BTMP_BLE_READ_REG_TYPE       (0x21)

int zt_bt_send_hci_cmd_with_event(struct hif_node_st* hif_node,
    uint16_t op_code, uint8_t* payload, uint8_t payload_len,
    uint8_t event_type, uint8_t* event, uint32_t* event_len)
{
    int ret = -ERR_NODEV;

    if (!hif_node) {
        return -ERR_INVAL;
    }

    if (hif_node->hif_dev.hif_type == HIF_USB) {
        ret = zt_btusb_send_hci_cmd_with_event(hif_node, op_code, payload, payload_len, event_type, event, event_len);
    } else if (hif_node->hif_dev.hif_type == HIF_UART) {
        ret = zt_btserial_send_hci_cmd_with_event(hif_node, op_code, payload, payload_len, event_type, event, event_len);
    }

    return ret;
}

static int get_opcode_and_param_len(uint8_t type, struct parse_cmd *parse)
{
    uint8_t target, wr_type;

    target = get_value_by_shifting_right((type & REG_OP_TARGET), REG_OP_TARGET_OFFSET);
    wr_type = get_value_by_shifting_right((type & REG_OP_TYPE), REG_OP_TYPE_OFFSET);

    ztop_log_info("type = %d target = %d, wr_type = %d", type, target, wr_type);
    switch (target) {
        case SOC_REG:
            parse->opcode = (wr_type == REG_RD) ? HCI_VSC_RD_REG: HCI_VSC_WR_REG;
            parse->param_len = (wr_type == REG_RD) ? 4: 8;
            parse->reg_priv.addr_len = 4;
            break;
        case RF_REG:
            parse->opcode = (wr_type == REG_RD) ? HCI_VSC_RF_REG_RD: HCI_VSC_RF_REG_WR;
            parse->param_len = (wr_type == REG_RD) ? 2: 6;
            parse->reg_priv.addr_len = 2;
            break;
        case BLE_REG:
            parse->opcode = (wr_type == REG_RD) ? HCI_VSC_BLE_REG_RD: HCI_VSC_BLE_REG_WR;
            parse->param_len = (wr_type == REG_RD) ? 2: 6;
            parse->reg_priv.addr_len = 2;
            break;
        default:
            return -1;
    }

    return 0;
}

/*
 *                   --------------------------------------------------------------
 *                   |     cmd     |  access_type  |  addr/offset  |     value    |
 *                   --------------------------------------------------------------
 * soc reg write:    |   reg_rw    |    0x00       |  0xXXXXXXXX   |  0xXXXXXXXX  |
 *                   --------------------------------------------------------------
 * soc reg read:     |   reg_rw    |    0x01       |  0xXXXXXXXX   |     NONE     |
 *                   --------------------------------------------------------------
 * rf reg write:     |   reg_rw    |    0x10       |    0xXXXX     |  0xXXXXXXXX  |
 *                   --------------------------------------------------------------
 * rf reg read:      |   reg_rw    |    0x11       |    0xXXXX     |     NONE     |
 *                   --------------------------------------------------------------
 * ble reg write:    |   reg_rw    |    0x20       |    0xXXXX     |  0xXXXXXXXX  |
 *                   --------------------------------------------------------------
 * ble reg read:     |   reg_rw    |    0x21       |    0xXXXX     |     NONE     |
 *                   --------------------------------------------------------------
 * e,g: soc reg write: reg_rw 0x00,0x21000000,0x12345678
 *      soc reg read:  reg_rw 0x01,0x21000000
 *      rf reg write:  reg_rw 0x10,0x488,0x12345678
 *      rf reg read:   reg_rw 0x11,0x488
 *      ble reg write: reg_rw 0x20,0x488,0x12345678
 *      ble reg read:  reg_rw 0x21,0x488
 */
int zt_btmp_reg_rw(void *handle, uint8_t type, uint32_t addr, uint32_t *val)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    uint8_t event_buf[HCI_MAX_EVENT_SIZE] = {0};
    uint32_t recv_evt_size = 0;
    uint8_t param_buf[HCI_MAX_EVENT_SIZE] = {0};
    uint32_t value = 0;
    struct parse_cmd parse = {0};
    uint8_t wr_type;
    uint8_t *p_array_buf;
    int ret;

    if (!hif_node) {
        ztop_log_err("handle is NULL, read soc reister fail");
        return -1;
    }

    if (!val) {
        ztop_log_err("The val variable is NULL");
        return -1;
    }

    /* init parse variable */
    parse.param_buf = param_buf;
    p_array_buf = param_buf;
    wr_type = get_value_by_shifting_right((type & REG_OP_TYPE), REG_OP_TYPE_OFFSET);
    ret = get_opcode_and_param_len(type, &parse);
    if (ret < 0) {
        ztop_log_err("get parse args fail");
        return -1;
    }

    /* get opcode and param_len */
    ztop_log_info("opcode = 0x%x, param_len = %d", parse.opcode, parse.param_len);

    if (parse.reg_priv.addr_len == ZT_BTMP_SOC_RW_ADDR_LEN) {
        /* write address to buffer */
        uint32_t_to_stream(p_array_buf, addr);
    } else {
        /* write address offset to buffer */
        uint16_t_to_stream(p_array_buf, addr);
    }
    parse.reg_priv.address = addr;

    if (wr_type == REG_WR) {
        /* value */
        value = *val;
        /* write value to buffer */
        uint32_t_to_stream(p_array_buf, value);
        parse.reg_priv.value= *val;
    }

    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        parse.opcode,
                                        parse.param_buf,
                                        parse.param_len,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event_buf,
                                        &recv_evt_size);
    if (ret < 0) {
        ztop_log_err("read soc reister fail, ret = %d", ret);
        return ret;
    }

    if (wr_type == REG_RD) {
        p_array_buf = &event_buf[HCI_EVT_CMD_CMPL_PARAM_DATA_BYTE + parse.reg_priv.addr_len];

        stream_to_uint32_t(value, p_array_buf);
        *val = value;
    }

    return ret;
}

ZT_DLL_EXPORT int zt_mp_btcore_read_soc_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_SOC_READ_REG_TYPE, addr, val);
}

ZT_DLL_EXPORT int zt_mp_btcore_write_soc_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_SOC_WRITE_REG_TYPE, addr, val);
}

ZT_DLL_EXPORT int zt_mp_btcore_read_rf_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_RF_READ_REG_TYPE, addr, val);
}

ZT_DLL_EXPORT int zt_mp_btcore_write_rf_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_RF_WRITE_REG_TYPE, addr, val);
}

ZT_DLL_EXPORT int zt_mp_btcore_read_ble_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_BLE_READ_REG_TYPE, addr, val);
}

ZT_DLL_EXPORT int zt_mp_btcore_write_ble_rigister(void *handle, uint32_t addr, uint32_t *val)
{
    return zt_btmp_reg_rw(handle, ZT_BTMP_BLE_WRITE_REG_TYPE, addr, val);
}


#define BT_SCAN_INTERVAL            0x200
#define BT_SCAN_WINDOW              0x12
int bt_device_test_mode_enable(void *handle)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    uint8_t payload_buf[HCI_CMD_LEN_MAX];
    uint8_t event[HCI_EVT_LEN_MAX];
    uint32_t event_len;
    int ret;

    if (!hif_node) {
        ztop_log_err("handle is NULL, test mode enable fail");
        return -1;
    }
    //Set BT HCI Scan Enable
    payload_buf[0] = 3;
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_WRITE_SCAN_ENABLE,
                                        payload_buf,
                                        LEN_1_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set BT HCI Scan Enable Fail");
        return ret;
    }

    //Set BT HCI Test Mode
    payload_buf[0] = 0x02;
    payload_buf[1] = 0x00;
    payload_buf[2] = 0x02;
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_SET_EVENT_FILTER,
                                        payload_buf,
                                        LEN_3_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set BT HCI Test Mode Fail");
        return ret;
    }

    /* set DUT mode */
    payload_buf[0] = 0x00;
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_ENABLE_DEV_UNDER_TEST_MODE,
                                        payload_buf,
                                        LEN_0_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set DUT mode Fail");
        return ret;
    }

    //Set PAGE SCAN
    //page sacn Interval:
    payload_buf[0] = BT_SCAN_INTERVAL & 0xff;
    payload_buf[1] = (BT_SCAN_INTERVAL & 0xff00) >> 8;

    //page sacn window
    payload_buf[2] = BT_SCAN_WINDOW & 0xff;
    payload_buf[3] = (BT_SCAN_WINDOW & 0xff00) >> 8;
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_WRITE_PAGESCAN_CFG,
                                        payload_buf,
                                        LEN_4_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set PAGE SCAN Fail");
        return ret;
    }

    //Set INQUIRY SCAN
    //Inquiry sacn Interval:
    payload_buf[0] = BT_SCAN_INTERVAL & 0xff;
    payload_buf[1] = (BT_SCAN_INTERVAL & 0xff00) >> 8;

    //Inquiry sacn window
    payload_buf[2] = BT_SCAN_WINDOW & 0xff;
    payload_buf[3] = (BT_SCAN_WINDOW & 0xff00) >> 8;
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_WRITE_INQUIRYSCAN_CFG,
                                        payload_buf,
                                        LEN_4_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set INQUIRY SCAN Fail");
        return ret;
    }

    return 0;
}

ZT_DLL_EXPORT int zt_mp_btcore_test_mode_enable(void *handle)
{
    return bt_device_test_mode_enable(handle);
}

#if 0
int bt_device_set_hci_reset(void *handle)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    unsigned char payload_buf[LEN_11_BYTE];
    unsigned char event_buf[HCI_EVT_LEN_MAX];
    uint32_t event_len = 0;
    int ret;

    //Send standard hci reset command
    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_RESET,
                                        payload_buf,
                                        LEN_0_BYTE,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event_buf,
                                        &event_len);
    if (ret < 0) {
        ztop_log_err("Set reset fail");
        return ret;
    }

    if (event_buf[HCI_EVT_CMD_CMPL_STATUS_RET_BYTE] != 0x00) {
        ztop_log_err("Reset event fail");
    }

    return ret;
}

ZT_DLL_EXPORT int zt_mp_btcore_hci_reset(void *handle)
{
    return bt_device_set_hci_reset(handle);
}
#endif

struct bt_chip_info_tag {
    uint8_t hci_version;
    uint16_t hci_sub_version;
    uint16_t manufactur_id;
    uint8_t lmp_version;
    uint16_t lmp_sub_version;
};

#define EVT_HCI_VERSION         6
#define EVT_HCI_SUBVERSION      7
#define EVT_HCI_LMPVERSION      9
#define EVT_HCI_MANUFACTUR_ID   10
#define EVT_HCI_LMPSUBVERSION   12

#define version_build(buf, off)       (buf[off])
#define sub_version_buid(buf, off)    ((buf[off + 1] << 8) | buf[off])

int bt_device_get_bt_chip_version_info(void *handle)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    uint8_t payload_buf[HCI_CMD_LEN_MAX] = {0};
    uint8_t event_buf[HCI_EVT_LEN_MAX] = {0};
    uint32_t event_len = 0;
    uint8_t payload_Len = 0;
    int ret = 0;
    struct bt_chip_info_tag bt_info;

    ret = zt_bt_send_hci_cmd_with_event(hif_node,
                                        HCI_READ_LOCAL_VERSION_INFO,
                                        payload_buf,
                                        payload_Len,
                                        HCI_COMMAND_COMPLETE_EVENT,
                                        event_buf,
                                        &event_len);
    if (ret) {
        ztop_log_err("can't get chip info");
        return ret;
    }

    /* get hci_version 1byte */
    bt_info.hci_version = version_build(event_buf, EVT_HCI_VERSION);
    /* get hci_sub_version 2bytes. */
    bt_info.hci_sub_version = sub_version_buid(event_buf, EVT_HCI_SUBVERSION);
    /* get manufacturer id 2bytes. */
    bt_info.manufactur_id = sub_version_buid(event_buf, EVT_HCI_MANUFACTUR_ID);
    /* get lmp_version 1byte */
    bt_info.lmp_version = version_build(event_buf, EVT_HCI_LMPVERSION);
    /* get lmp_sub_version 2bytes. */
    bt_info.lmp_sub_version = sub_version_buid(event_buf, EVT_HCI_LMPSUBVERSION);

    /* print chip info */
    ztop_log_info("chip info:");
    ztop_log_info("hci_version = 0x%x", bt_info.hci_version);
    ztop_log_info("hci_sub_version = 0x%x", bt_info.hci_sub_version);
    ztop_log_info("manufactur_id = 0x%x", bt_info.manufactur_id);
    ztop_log_info("lmp_version = 0x%x", bt_info.lmp_version);
    ztop_log_info("lmp_sub_version = 0x%x", bt_info.lmp_sub_version);

    return 0;
}

ZT_DLL_EXPORT int zt_mp_btcore_get_version_info(void *handle)
{
    return bt_device_get_bt_chip_version_info(handle);
}

