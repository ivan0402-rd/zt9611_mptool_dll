#include "zt_types.h"
#include "zt_hif.h"
#include "zt9611_desc.h"
#include "fw_download.h"
#include "zt_hci2ahb.h"
#include "zt_log.h"

const struct device_info_ops __zt9611_usb_device_info = {
	.tx_desc_size = 0,

	.power_on = NULL,
	.power_off = NULL,
	.load_firmware = zt9611_load_firmware,
	.fill_tx_desc = NULL,
};

// AON reg
#define AON_SYM_PWC_ISO_FUNC_EN_REG         0x0
#define AON_SYM_FEN_WLMCU_BIT               26 // wl_cpu_rstn
#define AON_SYM_SW_BOOT_BIT                 8 // sw boot

#define AON_SYM_PMC_CTRL                    0x4
#define AON_SYM_WL_SUSEN_BIT                11

#define AON_OR_WORD0010                     0x10
#define AON_WL_DFE_640M_CLK_EN_BIT          4
#define AON_WL_DFE_640M_CLK_EN_MASK         (0x1 << AON_WL_DFE_640M_CLK_EN_BIT)
#define AON_WL_DFE_480M_CLK_EN_BIT          5
#define AON_WL_DFE_480M_CLK_EN_MASK         (0x1 << AON_WL_DFE_480M_CLK_EN_BIT)
#define AON_BT_PLFCK_EN_BIT                 8
#define AON_BT_PLFCK_EN_MASK                (0x1 << AON_BT_PLFCK_EN_BIT)
#define AON_BT_CPU_RESET_BIT                10
#define AON_BT_CPU_RESET_MASK               (0x1 << AON_BT_CPU_RESET_BIT)
#define AON_BT_PLT_RESET_BIT                11
#define AON_BT_PLT_RESET_MASK               (0x1 << AON_BT_PLT_RESET_BIT)
#define AON_BTCPU_X48_CLKEN_BIT             15
#define AON_BTCPU_X48_CLKEN_MASK            (0x1 << AON_BTCPU_X48_CLKEN_BIT)

#define AON_OR_WORD0014                     0x14
#define AON_BT_HCIDMA_RESET_BIT             9
#define AON_BT_HCIDMA_RESET_MASK            (0x1 << AON_BT_HCIDMA_RESET_BIT)
#define AON_BT_GENLP_RSTN_BIT               14
#define AON_BT_GENLP_RSTN_MASK              (0x1 << AON_BT_GENLP_RSTN_BIT)
#define AON_BT_32K_CLKEN_BIT                27
#define AON_BT_32K_CLKEN_MASK               (0x1 << AON_BT_32K_CLKEN_BIT)
#define AON_BT_480M_CLKEN_BIT               31
#define AON_BT_480M_CLKEN_MASK              (0x1 << AON_BT_480M_CLKEN_BIT)

#define AON_OR_WORD0018                     0x18
#define AON_CLK_32K_SOURCE_SELECT_BIT       15
#define AON_CLK_32K_SOURCE_SELECT_MASK      (0x1 << AON_CLK_32K_SOURCE_SELECT_BIT)

#define AON_SYM_REG_LOCK_REG                0x1C
#define AON_SYM_LOCK_WD040_BIT              4
#define AON_SCI_AC_INDEX_SEL_BIT            12
#define AON_SCI_AC_INDEX_SEL_MASK           (0x3 << AON_SCI_AC_INDEX_SEL_BIT)
#define AON_HCI_AC_INDEX_SEL_BIT            16
#define AON_HCI_AC_INDEX_SEL_MASK           (0x3 << AON_HCI_AC_INDEX_SEL_BIT)
#define AON_WL_FW_INDEX_SEL_BIT             20
#define AON_WL_FW_INDEX_SEL_MASK            (0x3 << AON_WL_FW_INDEX_SEL_BIT)

#define AON_SYM_WLGP_MUXCFG_REG             0x40
#define AON_SYM_SIC_SWRST_BIT               11

#define AON_SYM_WLFUNC_CTRL_REG             0x68
#define AON_BT_FUNC_EN_BIT                  18

#define AON_SYM_REG_CTRL_REG                0xCC
#define AON_SYS_REG_CTRL_VAL                0x2D

#define AON_SYM_SYS_CFG_REG0                0xF0
#define AON_POWER_ON_READY_BIT              9

#define AON_SYM_SYS_CFG_REG1                0xF4
#define AON_HCI_SEL_MUX_BIT                 12

#define AON_SW_INTERRUPT_REG                0x10C
#define AON_SW_WL_RST_SRC_BIT               8
#define AON_SW_WL_RST_INT_BIT               4

#define AON_RTL_VERSION_REG                 0x110
#define AON_FPGA_VERSION_REG                0x114

#define AON_WL_CPU_RST_BOOT_VECTOR_REG      0x1018
#define AON_BT_CPU_RST_BOOT_VECTOR_REG      0x101C

#define AON_SYM_MCU_EXT_CTRL_REG            0x1080
#define HCI_TX_RESET_ENABLE_BIT             25

#define AON_FW_DEBUG0_REG                   0x10E0
#define BOOT_ROM_COMPLETE_BIT               31
#define AON_FW_DEBUG1_REG                   0x10E4
#define AON_FW_DEBUG2_REG                   0x10E8
#define AON_FW_DEBUG3_REG                   0x10EC
#define AON_FW_DEBUG4_REG                   0x10F0
#define AON_FW_DEBUG5_REG                   0x10F4
#define AON_FW_DEBUG6_REG                   0x10F8
#define AON_FW_DEBUG7_REG                   0x10FC

#define AON_FW_RST_DONE_FLAG                0x1234

#define AON_FW_RUN_FLAG_REG                 AON_FW_DEBUG0_REG
#define AON_FW_RUN_FLAG_MAGIC_VAL           0x55AA

#define AON_FW_STATE_REG                    AON_FW_DEBUG7_REG

#define AON_GPIO_MODE0_REG                  0x1100 // GPIO 0-7
#define AON_GPIO_MODE1_REG                  0x1104 // GPIO 8-15
#define AON_GPIO_MODE2_REG                  0x1108 // GPIO 16-23
#define AON_GPIO_MODE3_REG                  0x110C // GPIO 24-31
#define AON_GPIO_MODE4_REG                  0x1110 // GPIO 32

#define AON_GPIO_PU0                        0x1120

#define SIDEROAD_BASE_ADDR                  0x2402B000
#define SET_FW_ADDR_REG                     (SIDEROAD_BASE_ADDR + 0x0028)
#define SIDEROAD_UDISK_DMA_STATE_REG        (SIDEROAD_BASE_ADDR + 0x00E0)
#define SIDEROAD_DMA_BUSY_BIT               7
#define SIDEROAD_RX_DMA_BUSY_BIT            8
#define SIDEROAD_TX_DMA_BUSY_BIT            9
#define SIDEROAD_HW_FLOW_CTRL_RETRY_CNT     500 // 硬件流控，软件判?�时?�retry次数

#define LMAC_FW_RUN_ADDR                    0x60030000
#define MAC_CTRL_BASE_ADDR                  0x28000000

/* ============================= AGC Register ============================= */
#define SYS_ADDR_TO_WIFI6(addr)             (MAC_CTRL_BASE_ADDR | (addr))

/* System Controller Registers */
#define SYSCTRL_SIGNATURE_ADDR          0x00900000

/* Modem Status */
#define MDM_HDMCONFIG_ADDR                  0x00C00000
/* Clock gating configuration */
#define MDM_MEMCLKCTRL0_ADDR                0x00C00848
#define MDM_CLKGATEFCTRL0_ADDR              0x00C00874
#define CRM_CLKGATEFCTRL0_ADDR              0x00940010


/* AGC RAM */
#define PHY_AGC_UCODE_ADDR                  0x00C0A000

/* RIU */
#define RIU_RWNXVERSION_ADDR                0x00C0B000
#define RIU_RWNXDYNAMICCONFIG_ADDR          0x00C0B008
#define RIU_AGCMEMBISTSTAT_ADDR             0x00C0B238
#define RIU_AGCMEMSIGNATURESTAT_ADDR        0x00C0B23C

/* RF ITF */
#define FPGAB_MPIF_SEL_ADDR                 0x00C10030
#define RF_V6_DIAGPORT_CONF1_ADDR           0x00C10010
#define RF_v6_PHYDIAG_CONF1_ADDR            0x00C10018

#define RF_V7_DIAGPORT_CONF1_ADDR           0x00F10010
#define RF_v7_PHYDIAG_CONF1_ADDR            0x00F10018

/// RFMODE field mask
#define MDM_RFMODE_MASK     ((uint32_t)0x000F0000)
/// RFMODE field LSB position
#define MDM_RFMODE_LSB      16
#define __MDM_PHYCFG_FROM_VERS(v)  (((v) & MDM_RFMODE_MASK) >> MDM_RFMODE_LSB)

/// AGC load version field mask
#define RIU_AGC_LOAD_MASK          ((uint32_t)0x00C00000)
/// AGC load version field LSB position
#define RIU_AGC_LOAD_LSB           22
#define __RIU_AGCLOAD_FROM_VERS(v) (((v) & RIU_AGC_LOAD_MASK) >> RIU_AGC_LOAD_LSB)

#define __FPGA_TYPE(v)             (((v) & 0xFFFF0000) >> 16)

void zt9611_lmac_fw_dl_hw_pre(struct hif_node_st *hif_node)
{
    uint32_t addr;
    uint16_t val_16;

    /* important,not delete it,used for */
    addr = AON_FW_RUN_FLAG_REG;  // TBD: match with device download flag
    val_16 = 0;
    zt_wf_hw_write_reg(hif_node, addr, &val_16, sizeof(val_16));

    /* TBD: check with IC, whether to be deleted */
    addr = AON_SYM_REG_LOCK_REG;
    zt_wf_hw_read_reg(hif_node, addr, &val_16, sizeof(val_16));
    if(val_16 & (1 << AON_SYM_LOCK_WD040_BIT)) {
        val_16 &= (~(1 << AON_SYM_LOCK_WD040_BIT));
        zt_wf_hw_write_reg(hif_node, addr, &val_16, sizeof(val_16));
    }
}

int set_fw_ram_addr(struct hif_node_st *hif_node, uint32_t fw_addr)
{
    uint32_t addr = SET_FW_ADDR_REG;
    uint32_t val = fw_addr;

    if (zt_hci2ahb_write_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("write reg[%#x] fail", addr);
        return -1;
    }
    val = 0;
    if (zt_hci2ahb_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    if (val != fw_addr) {
        ztop_log_err("set fw ram addr fail, read val[%#x], expected val[%#x]", val, fw_addr);
        return -1;
    }
    return 0;
}

int hci_reset(struct hif_node_st *hif_node)
{
    uint32_t reg_addr, reg_data;

    reg_addr = AON_SYM_MCU_EXT_CTRL_REG;
    if (zt_wf_hw_read_reg(hif_node, reg_addr, &reg_data, sizeof(reg_data)) != 0) {
        ztop_log_err("hci_reset fail. zt9611 read reg[%#x] fail", reg_addr);
        return -1;
    }

    reg_data &= ~(1 << HCI_TX_RESET_ENABLE_BIT);
    zt_wf_hw_write_reg(hif_node, reg_addr, &reg_data, sizeof(reg_data));
    reg_data |= (1 << HCI_TX_RESET_ENABLE_BIT);
    zt_wf_hw_write_reg(hif_node, reg_addr, &reg_data, sizeof(reg_data));
    ztop_log_info("hci_reset succ\n");

    return 0;
}

static void pinmux_and_gpio_config(struct hif_node_st *hif_node)
{
    uint32_t addr;
    uint32_t val;
    addr = AON_GPIO_MODE0_REG;
    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("AON_GPIO_MODE0_REG:[%#x] = %#x", addr, val);
    val = 0x5555;
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

#if 1 /* SDIO 封�?使用GPIO 27&28 作为DBG_UART  */
    addr = AON_GPIO_MODE3_REG;
    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("read reg[%#x] = %#x", addr, val);

    val = (0x0 << 0     //32k
        | 0x0 << 4      //
        | 0x0 << 8      //
        | 0x2 << 12     //sdio wf_uart_rxd
        | 0x2 << 16     //sdio wf_uart_txd
        | 0x0 << 20     //
        | 0x0 << 24     //
        | 0x0 << 28     //
    );
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("read reg[%#x] = %#x", addr, val);
#endif

#if 1 /* USB 封�?使用GPIO 13&14 作为DBG_UART  */
    addr = AON_GPIO_MODE1_REG;

    val = (0x0 << 0     //
        | 0x0 << 4      //
        | 0x0 << 8      //
        | 0x0 << 12     //
        | 0x1 << 16     //default gpio12
        | 0x0 << 20     //usb wf_uart_rxd
        | 0x0 << 24     //usb wf_uart_txd
        | 0x0 << 28     //
    );

    /*val = (0x0 << 0     //
        | 0x0 << 4      //
        | 0x0 << 8      //
        | 0x0 << 12     //
        | 0x1 << 16     //default gpio12
        | 0x4 << 20     //usb bt_uart_rxd
        | 0x4 << 24     //usb bt_uart_txd
        | 0x0 << 28     //
    );*/

    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("read reg[%#x] = %#x", addr, val);
#endif

    /* ?�置对�?GPIO管�?上�???*/
    addr = AON_GPIO_PU0;
    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("gpio pu0 read reg[%#x] = %#x", addr, val);

    val |= ((1 << 13) | (1 << 14) | (1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) | (1 << 27) | (1 << 28));
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("gpio pu0 read reg[%#x] = %#x", addr, val);
    ztop_log_info("Open slot0 with wl_dbg_uart success");
}

int sideroad_txd_send_check(struct hif_node_st *hif_node)
{
    uint32_t reg_addr, reg_data;
    uint32_t i = 0;
    int ret = -1;

    reg_addr = SIDEROAD_UDISK_DMA_STATE_REG;
    while (1) {
        if (zt_hci2ahb_read_reg(hif_node, reg_addr, &reg_data, sizeof(reg_data)) != 0) {
            ztop_log_err("dev:zt9611 read reg[%#x] fail\n", reg_addr);
            break;
        }

        if (!(((reg_data) >> (SIDEROAD_TX_DMA_BUSY_BIT)) & ((uint32_t)0x1))) {
            ret = 0;
            break;
        }
        i++;
        if (i > SIDEROAD_HW_FLOW_CTRL_RETRY_CNT) {
            ztop_log_err("wait sideroad tx dma quit busy timeout");
            ret = -1;
            break;
        }
        printf("i ==== %d\n\n", i);
    }
    return ret;
}


int zt9611_wf_power_on(struct hif_node_st *hif_node)
{
    uint32_t val;
    uint32_t addr;
    int timeout_cnt;

    /* strap pin上电模�? */
    addr = AON_SYM_PWC_ISO_FUNC_EN_REG;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("zt9611 read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_info("power_on mode: %s", ((val >> AON_SYM_SW_BOOT_BIT) & 0x1) ? "soft power_on" : "hard power_on");

    /* hci sel(usb/sdio) */
    addr = AON_SYM_SYS_CFG_REG1;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("zt9611 read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_info("HCI_SEL: %s", ((val >> AON_HCI_SEL_MUX_BIT) & 0x1) ? "USB" : "SDIO");

    /* BIT[18] whether bt is enable in efuse. */
    addr = AON_SYM_WLFUNC_CTRL_REG;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("zt9611 read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_info("reg[%#x]: %#x, BIT[18](bt %s)", addr, val,
            ((val >> AON_BT_FUNC_EN_BIT) & 0x1) ? "enable" : "disable");

    addr = AON_FW_STATE_REG;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("zt9611 read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_dbg("reg[%#x]: %#x\r\n", addr, val);
    if (val == 0xaaaaaaaa) {
        ztop_log_info("suspend state to power on");
        /* TODO: SIDO TYPE will do sth, skip */

        /* TBD: wait eda&IC supply configration[suspend] */
    } else {
        val = 0xaaaaaaaa;
        ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
        zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
        ztop_log_info("zt9611 first state to power on",);
    }
    ztop_log_info("zt9611 wait for auto power on...");

    addr = AON_SYM_SYS_CFG_REG0;
    /* read reg 0xf0, until bit[9] == 1 */
    timeout_cnt = 5000;
    while (timeout_cnt) {
        if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
            ztop_log_err("zt9611 read reg[%#x] fail", addr);
            return -1;
        }

        if (val & (1 << AON_POWER_ON_READY_BIT)) {
            ztop_log_warn("zt9611 check bit9 power_on_ready == 1 done. addr = 0x%x, val = 0x%x", addr, val);
            break;
        }
        timeout_cnt--;
    }
    ztop_log_dbg("reg[%#x]: %#x, timeout_cnt:%u", addr, val, timeout_cnt);
    if (timeout_cnt == 0) {
        ztop_log_err("zt9611 power on fail",);
        return -1;
    }

    addr = AON_WL_CPU_RST_BOOT_VECTOR_REG;
    val = LMAC_FW_RUN_ADDR;
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);

    hci_reset(hif_node);
    zt9611_lmac_fw_dl_hw_pre(hif_node);
    pinmux_and_gpio_config(hif_node);
    ztop_log_info("zt9611 power on success");
    return 0;
}

int run_lmac_fw(struct hif_node_st *hif_node)
{
    uint32_t addr = AON_SYM_PWC_ISO_FUNC_EN_REG;
    uint32_t val = 0;

    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }

    ztop_log_dbg("read addr[%#x]: %#x", addr, val);
    val &= (~(1 << AON_SYM_FEN_WLMCU_BIT));
    ztop_log_dbg("write %#x -> addr[%#x]", val, addr);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    Sleep(10);
    val |= (1 << AON_SYM_FEN_WLMCU_BIT);
    ztop_log_dbg("write %#x -> addr[%#x]", val, addr);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_dbg("read addr[%#x]: %#x", addr, val);
    return 0;
}

int zt9611_wait_wifi_dfeclk_enable(struct hif_node_st *hif_node, uint32_t timeout_ms)
{
    uint32_t addr = AON_OR_WORD0010;
    uint32_t val = 0;

    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail\r\n", addr);
        return -1;
    }

    while(!((val & AON_WL_DFE_640M_CLK_EN_MASK) &&
            (val & AON_WL_DFE_480M_CLK_EN_MASK))) {
        Sleep(1);
        timeout_ms --;
        if (!timeout_ms) {
            ztop_log_err("wait wifi fw enable dfe clk timeout");
            return -1;
        }
        if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
            ztop_log_err("read reg[%#x] fail", addr);
            return -1;
        }
    }

    ztop_log_info("wifi fw enable dfe clk success");
    return 0;
}

int zt9611_get_rf_version(struct hif_node_st *hif_node, uint32_t *ver)
{
    uint32_t val;
    uint32_t addr = SYS_ADDR_TO_WIFI6(MDM_HDMCONFIG_ADDR);

    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    *ver = val;
    return 0;
}

int zt9611_get_mdm_phycfg(struct hif_node_st *hif_node, uint32_t *mdm)
{
    uint32_t ver;

    if (zt9611_get_rf_version(hif_node, &ver) != 0) {
        return -1;
    }

    ver = __MDM_PHYCFG_FROM_VERS(ver);

    switch(ver) {
        case MDM_PHY_CONFIG_TRIDENT:
        case MDM_PHY_CONFIG_ELMA:
        case MDM_PHY_CONFIG_KARST:
            break;
        default:
            ztop_log_err("bad rf version:%#x", ver);
            return -1;
    }
    *mdm = ver;
    return 0;
}

int zt9611_get_agc_load_version(struct hif_node_st *hif_node, uint32_t rf,
                                         uint32_t *clkctrl_addr, uint8_t *ver)
{
    uint32_t addr, val;

    if (rf != MDM_PHY_CONFIG_KARST) { /* Trident and Elma PHY use old method */
        *clkctrl_addr = MDM_MEMCLKCTRL0_ADDR;
        *ver = 0;
        return 0;
    }
    addr = SYS_ADDR_TO_WIFI6(SYSCTRL_SIGNATURE_ADDR);
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail, when get agc version", addr);
        return -1;
    }
    ztop_log_dbg("read reg[%#x]: %#x", addr, val);
    if (__FPGA_TYPE(val) == 0xc0ca) {
        *clkctrl_addr = CRM_CLKGATEFCTRL0_ADDR;
    } else {
        *clkctrl_addr = MDM_CLKGATEFCTRL0_ADDR;
    }
    /* Read RIU version register */
    addr = SYS_ADDR_TO_WIFI6(RIU_RWNXVERSION_ADDR);
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail, when get agc version", addr);
        return -1;
    }
    ztop_log_dbg("read reg[%#x]: %#x", addr, val);
    *ver = __RIU_AGCLOAD_FROM_VERS(val);

    return 0;
}

int zt9611_stop_agc_fsm(struct hif_node_st *hif_node, uint32_t agc, uint32_t *agc_ctl,
                              uint32_t* mem_clk, uint8_t agc_ver, uint32_t clkctrl_addr)
{
    uint32_t addr, val;

    /* First read agcctnl and clock registers */
    addr = SYS_ADDR_TO_WIFI6(clkctrl_addr);
    if (zt_wf_hw_read_reg(hif_node, addr, mem_clk, sizeof(*mem_clk)) != 0) {
        ztop_log_err("read reg[%#x] fail, when stop agc fsm", addr);
        return -1;
    }

    /* Stop state machine : xxAGCCNTL0[AGCFSMRESET]=1 */
    addr = SYS_ADDR_TO_WIFI6(agc);
    if (zt_wf_hw_read_reg(hif_node, addr, agc_ctl, sizeof(*agc_ctl)) != 0) {
        ztop_log_err("read reg[%#x] fail, when stop agc fsm", addr);
        return -1;
    }
    val = *agc_ctl;
    val |= ZT_BIT(12);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    /* Force clock */
    addr = SYS_ADDR_TO_WIFI6(clkctrl_addr);
    val = *agc_ctl;
    if (agc_ver > 0) {
        val |= ZT_BIT(29);
    } else {
        val &= ~(ZT_BIT(3));
    }
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    return 0;
}

int zt9611_start_agc_fsm(struct hif_node_st *hif_node, uint32_t agc, uint32_t agc_ctl,
                                uint32_t mem_clk, uint8_t agc_ver, uint32_t clkctrl_addr)
{
    uint32_t addr, val;

    /* Release clock */
    addr = SYS_ADDR_TO_WIFI6(clkctrl_addr);
    if (agc_ver > 0) {
        val = mem_clk & ~(ZT_BIT(29));
    } else {
        val = mem_clk | ZT_BIT(3);
    }
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    /* Restart state machine: xxAGCCNTL0[AGCFSMRESET]=0 */
    addr = SYS_ADDR_TO_WIFI6(agc);
    val = agc_ctl & ~(ZT_BIT(12));
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    return 0;
}

int zt9611_check_agc_status(struct hif_node_st *hif_node, uint8_t agc_ver)
{
    uint32_t addr, val;

    if (agc_ver != 1) {
        return 0;
    }

    /* Run BIST to ensure that the AGC RAM was correctly loaded */
    addr = SYS_ADDR_TO_WIFI6(RIU_RWNXDYNAMICCONFIG_ADDR);
    val = ZT_BIT(28);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    while (1) {
        if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
            ztop_log_err("read reg[%#x] fail", addr);
            return -1;
        }
        if (!(val & ZT_BIT(28))) {
            break;
        }
    }
    addr = SYS_ADDR_TO_WIFI6(RIU_AGCMEMBISTSTAT_ADDR);
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    if (!(val & ZT_BIT(0))) {
        addr = SYS_ADDR_TO_WIFI6(RIU_AGCMEMSIGNATURESTAT_ADDR);
        zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val));
        ztop_log_err("agc ram not loaded correctly reg[%#x]: %#x", addr, val);
        return -1;
    }

    return 0;
}


int zt9611_bt_power_on(struct hif_node_st *hif_node)
{
    uint32_t val;
    uint32_t addr;

    addr = AON_SYM_REG_CTRL_REG;
    val = AON_SYS_REG_CTRL_VAL;
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    addr = AON_OR_WORD0010;
    val = 0;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_dbg("read reg[%#x] val [%#x]", addr, val);
    val |= (AON_WL_DFE_640M_CLK_EN_MASK | AON_WL_DFE_480M_CLK_EN_MASK | AON_BT_PLFCK_EN_MASK | AON_BT_CPU_RESET_MASK |
             AON_BT_PLT_RESET_MASK | AON_BTCPU_X48_CLKEN_MASK);
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    addr = AON_OR_WORD0014;
    val = 0;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_dbg("read reg[%#x] val [%#x]", addr, val);
    val |= (AON_BT_HCIDMA_RESET_MASK | AON_BT_GENLP_RSTN_MASK | AON_BT_32K_CLKEN_MASK | AON_BT_480M_CLKEN_MASK);
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    addr = AON_OR_WORD0018;
    val = 0;
    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }
    ztop_log_dbg("read reg[%#x] val [%#x]", addr, val);
    val &= ~(AON_CLK_32K_SOURCE_SELECT_MASK);
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    addr = AON_GPIO_MODE0_REG;
    val = 0x117777;
    ztop_log_dbg("write reg[%#x]--> %#x", addr, val);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));
    ztop_log_info("BT power on succ");

    return 0;
}

int run_bt_fw(struct hif_node_st *hif_node)
{
    uint32_t addr = AON_OR_WORD0010;
    uint32_t val = 0;

    if (zt_wf_hw_read_reg(hif_node, addr, &val, sizeof(val)) != 0) {
        ztop_log_err("read reg[%#x] fail", addr);
        return -1;
    }

    val &= ~(AON_BT_CPU_RESET_MASK);
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    val |= AON_BT_CPU_RESET_MASK;
    zt_wf_hw_write_reg(hif_node, addr, &val, sizeof(val));

    return 0;
}

