#include "zt_types.h"
#include "zt_hif.h"
#include "ztop_mp.h"
#include "zt_log.h"

#define HCI2AHB_REG_TIMEOUT  0xFDE0
#define HCI2AHB_REG_ADDR     0xFDF0
#define HCI2AHB_REG_W_DATA   0xFDF4
#define HCI2AHB_REG_R_DATA   0xFDF8
#define HCI2AHB_REG_CTRL     0xFDFC  // access no aon reg

#define AON_SYM_REG_LOCK_REG                0x1C
#define AON_SYM_LOCK_WD040_BIT              4
#define AON_SCI_AC_INDEX_SEL_BIT            12
#define AON_SCI_AC_INDEX_SEL_MASK           (0x3 << AON_SCI_AC_INDEX_SEL_BIT)
#define AON_HCI_AC_INDEX_SEL_BIT            16
#define AON_HCI_AC_INDEX_SEL_MASK           (0x3 << AON_HCI_AC_INDEX_SEL_BIT)
#define AON_WL_FW_INDEX_SEL_BIT             20
#define AON_WL_FW_INDEX_SEL_MASK            (0x3 << AON_WL_FW_INDEX_SEL_BIT)

int zt_hci2ahb_read_reg(struct hif_node_st *hif_node, unsigned int addr, void* buf, int read_size)
{
    uint32_t val;
    uint32_t timeout_cnt = 1000;

    /* TODO: LISTV100 proc, handler it with chipcfg */
    if (addr < 0x10000) {
        return zt_hif_ctrl_read(hif_node, addr, buf, read_size);
    }
    while (timeout_cnt) {
        zt_hif_ctrl_read(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));
        if ((val & 0x4) == 0) {
            break;
        }
        timeout_cnt--;
    }
    if (timeout_cnt == 0) {
        ztop_log_err("read reg[%#x] timeout when reg reg[%#x]", HCI2AHB_REG_CTRL, addr);
        return -1;
    }
    zt_hif_ctrl_write(hif_node, HCI2AHB_REG_ADDR, &addr, sizeof(addr));

    /* set size */
    val = val & (~0x700);
    if (read_size == 4) {
        val |= 0x200;
    } else if (read_size == 2) {
        val |= 0x100;
    }

    /* enable */
    val |= ZT_BIT(1);
    val &= ~(ZT_BIT(0));
    zt_hif_ctrl_write(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));

    timeout_cnt = 1000;
    while(timeout_cnt) {
        zt_hif_ctrl_read(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));
        if ((val & 0x4) == 0) {
            break;
        }
        timeout_cnt--;
    }
    if (timeout_cnt == 0) {
        ztop_log_err("read reg[%#x] timeout when write reg[%#x]", HCI2AHB_REG_CTRL, addr);
        return -1;
    }
    if (val & 0x8) {
        ztop_log_err("usb reg reg fail, bus err\r\n");
        return -1;
    }
    /* TODO: just can read 4 bytes once?? */
    zt_hif_ctrl_read(hif_node, HCI2AHB_REG_R_DATA, buf, read_size);

    return 0;
}

int zt_hci2ahb_write_reg(struct hif_node_st *hif_node, unsigned int addr, void* data, int write_size)
{
    uint32_t val;
    uint32_t timeout_cnt = 1000;

    /* TODO: LISTV100 proc, handler it with chipcfg */
    if (addr < 0x10000) {
        return zt_hif_ctrl_write(hif_node, addr, data, write_size);
    }
    while (timeout_cnt) {
        zt_hif_ctrl_read(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));
        if ((val & 0x4) == 0) {
            break;
        }
        timeout_cnt--;
    }
    if (timeout_cnt == 0) {
        ztop_log_err("read reg[%#x] timeout when write reg[%#x]", HCI2AHB_REG_CTRL, addr);
        return -1;
    }
    zt_hif_ctrl_write(hif_node, HCI2AHB_REG_ADDR, &addr, sizeof(addr));
    zt_hif_ctrl_write(hif_node, HCI2AHB_REG_W_DATA, data, write_size);

    /* set size */
    val = val & (~0x700);
    if (write_size == 4) {
        val |= 0x200;
    } else if (write_size == 2) {
        val |= 0x100;
    }

    /* enable */
    val |= (ZT_BIT(1) | ZT_BIT(0));
    zt_hif_ctrl_write(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));

    timeout_cnt = 1000;
    while(timeout_cnt) {
        zt_hif_ctrl_read(hif_node, HCI2AHB_REG_CTRL, &val, sizeof(val));
        if ((val & 0x4) == 0) {
            break;
        }
        timeout_cnt--;
    }
    if (timeout_cnt == 0) {
        ztop_log_err("read reg[%#x] timeout when write reg[%#x]", HCI2AHB_REG_CTRL, addr);
        return -1;
    }
    if (val & 0x8) {
        ztop_log_err("usb write reg fail, bus err\r\n");
        return -1;
    }
    return 0;
}

#define CONTROL_SWITCH_TO_WCPU      0B00
#define CONTROL_SWITCH_TO_BCPU      0B10
int zt_hci2ahb_switch(struct hif_node_st *hif_node, bool sw)
{
    uint32_t addr = AON_SYM_REG_LOCK_REG;
    uint32_t val = 0;
    uint32_t select = CONTROL_SWITCH_TO_WCPU;

    if (sw) {
        select = CONTROL_SWITCH_TO_BCPU;
    }

    if (zt_hci2ahb_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail\r\n", addr);
        return -1;
    }

    if (((val & AON_HCI_AC_INDEX_SEL_MASK) >> AON_HCI_AC_INDEX_SEL_BIT) == select) {
        return 0;
    }

    /* clear all index */
    val &= ~(AON_SCI_AC_INDEX_SEL_MASK | AON_HCI_AC_INDEX_SEL_MASK | AON_WL_FW_INDEX_SEL_MASK);
    /* set index */
    val |= ((select << AON_SCI_AC_INDEX_SEL_BIT) |
            (select << AON_HCI_AC_INDEX_SEL_BIT) |
            (select << AON_WL_FW_INDEX_SEL_BIT));
    if (zt_hci2ahb_write_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("write reg[%#x] fail\r\n", addr);
        return -1;
    }

    ztop_log_info("switch hci2ahb to %s", (select == CONTROL_SWITCH_TO_WCPU) ? "WCPU" : "BCPU");
    return 0;
}

int zt_wf_hw_read_reg(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size)
{
    int ret;
    ret = zt_hci2ahb_switch(hif_node, 0);
    if (ret) {
        ztop_log_err("switch hci2ahb to 0 fail\n");
        return ret;
    }

    ret = zt_hci2ahb_read_reg(hif_node, addr, buf, read_size);
    if (ret != 0) {
        ztop_log_err("read reg[%#x] fail\r\n", addr);
        return ret;
    }

    return 0;
}

int zt_wf_hw_write_reg(struct hif_node_st *hif_node, unsigned int addr, void* data, int write_size)
{
    int ret;
    ret = zt_hci2ahb_switch(hif_node, 0);
    if (ret) {
        ztop_log_err("switch hci2ahb to 0 fail\n");
        return ret;
    }

    ret = zt_hci2ahb_write_reg(hif_node, addr, data, write_size);
    if (ret != 0) {
        ztop_log_err("write reg[%#x] fail\r\n", addr);
        return ret;
    }

    return 0;
}

int zt_bt_hw_read_reg(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size)
{
    int ret;
    ret = zt_hci2ahb_switch(hif_node, 1);
    if (ret) {
        ztop_log_err("switch hci2ahb to 1 fail\n");
        return ret;
    }

    ret = zt_hci2ahb_read_reg(hif_node, addr, buf, read_size);
    if (ret != 0) {
        ztop_log_err("read reg[%#x] fail\r\n", addr);
        return ret;
    }

    return 0;
}

int zt_bt_hw_write_reg(struct hif_node_st *hif_node, unsigned int addr, void *data, int write_size)
{
    int ret;
    ret = zt_hci2ahb_switch(hif_node, 1);
    if (ret) {
        ztop_log_err("switch hci2ahb to 1 fail\n");
        return ret;
    }

    ret = zt_hci2ahb_write_reg(hif_node, addr, data, write_size);
    if (ret != 0) {
        ztop_log_err("write reg[%#x] fail\r\n", addr);
        return ret;
    }

    return 0;
}

ZT_DLL_EXPORT int zt_wf_hw_read_reg_exp(void *handle, unsigned int addr, void *buf, int read_size)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    return zt_wf_hw_read_reg(hif_node, addr, buf, read_size);
}

ZT_DLL_EXPORT int zt_wf_hw_write_reg_exp(void *handle, unsigned int addr, void *data, int write_size)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    return zt_wf_hw_write_reg(hif_node, addr, data, write_size);
}

ZT_DLL_EXPORT int zt_bt_hw_read_reg_exp(void *handle, unsigned int addr, void *buf, int read_size)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    return zt_bt_hw_read_reg(hif_node, addr, buf, read_size);
}

ZT_DLL_EXPORT int zt_bt_hw_write_reg_exp(void *handle, unsigned int addr, void *data, int write_size)
{
    struct hif_node_st *hif_node = (struct hif_node_st*)handle;
    return zt_bt_hw_write_reg(hif_node, addr, data, write_size);
}


