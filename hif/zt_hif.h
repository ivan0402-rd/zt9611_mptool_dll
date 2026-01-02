#ifndef __ZT_HIF_H__
#define __ZT_HIF_H__

#include <stdint.h>
#include <stdbool.h>
#include "zt_usb.h"
#include "zt_serial.h"

#define ZT_SIZE_TO_PAGE_NUM(x)    ((x + 20 + 127)/128)
#define ZT_STATISTICS_INC(a)      (a = a + 1)

enum ztop_pkt_type {
	ZTOP_PKT_TYPE_FRAME      = 0x00,
	ZTOP_PKT_TYPE_CMD        = 0x01,
	ZTOP_PKT_TYPE_FW         = 0x02,
    ZTOP_PKT_TYPE_LOG,
    ZTOP_PKT_TYPE_MAX
};

/* old pkt type(listv200), can not be used directly in logic */
enum old_pkt_type {
    ZTOP_OLD_PKT_TYPE_CMD = 0,
    ZTOP_OLD_PKT_TYPE_FW,
    ZTOP_OLD_PKT_TYPE_REG,
    ZTOP_OLD_PKT_TYPE_FRAME,
    ZTOP_OLD_PKT_TYPE_MAX
};

enum ztop_sideroad_type {
    ZTOP_SIDERD_TYPE_E2A_MSG_CONFIRM = 0x01, // cfm
    ZTOP_SIDERD_TYPE_E2A_MSG_TRIGGER = 0x02, // ack
    ZTOP_SIDERD_TYPE_E2A_DBG_LOG     = 0x04, // trace_log
    ZTOP_SIDERD_TYPE_E2A_MSG_IND     = 0x08, // ind
};

static inline enum ztop_pkt_type ztop_pkt_type_old_to_new(enum old_pkt_type old_type)
{
    switch (old_type) {
        case ZTOP_OLD_PKT_TYPE_CMD:   return ZTOP_PKT_TYPE_CMD;
        case ZTOP_OLD_PKT_TYPE_FW:    return ZTOP_PKT_TYPE_FW;
        case ZTOP_OLD_PKT_TYPE_FRAME: return ZTOP_PKT_TYPE_FRAME;
        default: return ZTOP_PKT_TYPE_MAX;
    }
}

static inline enum old_pkt_type ztop_pkt_type_new_to_old(enum ztop_pkt_type type)
{
    switch (type) {
        case ZTOP_PKT_TYPE_CMD:   return ZTOP_OLD_PKT_TYPE_CMD;
        case ZTOP_PKT_TYPE_FW:    return ZTOP_OLD_PKT_TYPE_FW;
        case ZTOP_PKT_TYPE_FRAME: return ZTOP_OLD_PKT_TYPE_FRAME;
        default: return ZTOP_OLD_PKT_TYPE_MAX;
    }
}

typedef enum {
    HIF_USB,
    HIF_SDIO,
    HIF_PCI,
    HIF_UART
} hif_type_t;

enum tx_queue_idx {
	VO_QUEUE_INX = 0,
	VI_QUEUE_INX = 1,
	BE_QUEUE_INX = 2,
	BK_QUEUE_INX = 3,
	BCN_QUEUE_INX = 4,
	MGT_QUEUE_INX = 5,
	CMD_QUEUE_INX = 6,
	TX_QUEUE_NUM = 7
};

struct hif_node_st;
struct device_info_ops;

/*node operation*/
struct hif_node_ops {
	int (*hif_wf_data_write)(struct hif_node_st *node, unsigned int addr, char *data, int datalen);
	int (*hif_init)(struct hif_node_st *node);
	int (*hif_exit)(struct hif_node_st *node);
	int (*hif_wf_async_write)(struct hif_node_st* node, unsigned int addr, char* data, int datalen);
};

#define PRODUCT_DOWNLOAD_FW_BYPASS        (1U << 0)

struct hif_device {
    /* for hci type */
    hif_type_t hif_type;
    /* for usb */
    uint16_t vid;
    uint16_t pid;
    /* for uart serial */
    int com_idx;
    int baudrate;
    int bytesize;
    int stopbits;
    int parity;
    /* others */
    int firmware_type; // Only effective for uart
    const char* firmware;
};

struct hif_node_st {
    /*common part */
    struct hif_device hif_dev;
    uint32_t flags;
    const char *fw_dir;
	struct hif_node_ops *ops;
	struct device_info_ops *drv_ops;

	union {
		struct hif_usb_mngt  usb;
        struct hif_uart_mngt uart;
		//struct hif_sdio_mngt sdio;
		//struct hif_pci_mngt  pci;
		uint8_t test;
	} u;


	bool register_finish;

	/* Statistics packet info */
	uint32_t send_totol_cnt;
	uint32_t send_cmd_cnt;
	uint32_t send_data_cnt;
	uint32_t recv_totol_cnt;
	uint32_t recv_cmd_cnt;
	uint32_t recv_data_cnt;
	uint32_t recv_drop_cnt;

    /* some state */
	uint8_t tx_start;
	uint8_t mp_mode;

	/* fw download state */
#define ZTOP_FW_DOWNLOAD_MASK               0x7
#define ZTOP_FW_DOWNLOAD_INIT               (0x0 & ZTOP_FW_DOWNLOAD_MASK)
#define ZTOP_FW_DOWNLOAD_LOADING            (0x1 & ZTOP_FW_DOWNLOAD_MASK)
#define ZTOP_FW_DOWNLOAD_FINISH             (0x2 & ZTOP_FW_DOWNLOAD_MASK)
#define ZTOP_FW_SUB_SYSTEM_MASK             (0x3 << 3)
#define ZTOP_FW_SUB_SYSTEM_BT_RUN           ZT_BIT(3)
#define ZTOP_FW_SUB_SYSTEM_WF_RUN           ZT_BIT(4)

	uint32_t fw_state;

	/* sideroad msg handle info */
#define HIF_BULK_MSG_BUF_SIZE        1024
#define HIF_BULK_MSG_TIMEOUT         12000
#define HIF_BULK_FW_FINISH_TIMEOUT   10000
    HANDLE  cmd_mutex;
	HANDLE  h_event_fw;
	HANDLE  h_event_cmd;
    uint8_t  ack_compelte;
	uint8_t *fw_buffer;
	uint8_t *cmd_snd_buffer;
	uint8_t *cmd_rcv_buffer;
	uint16_t fw_size;
	uint16_t cmd_size;
};

/* driver info ops struct */
struct device_info_ops {
	uint8_t tx_desc_size;

	int (*power_on)(struct hif_node_st *hif_node);
	int (*power_off)(struct hif_node_st *hif_node);
	int (*load_firmware)(struct hif_node_st *hif_node);
	int (*parse_rx_desc)(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len);
	int (*fill_tx_desc)(struct hif_node_st *hif_node, uint8_t *buffer, uint16_t mpdu_length);
};

void zt_hif_bulk_fw_init(struct hif_node_st *hif_node);
int zt_hif_bulk_fw_wait(struct hif_node_st *hif_node, int timeout);
void zt_hif_bulk_fw_post(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len);
void zt_hif_bulk_cmd_init(struct hif_node_st *hif_node);
int zt_hif_bulk_cmd_wait(struct hif_node_st *hif_node, int timeout);
void zt_hif_bulk_cmd_post(struct hif_node_st *hif_node, uint8_t *buff, uint16_t len);
void zt_hif_msg_ack_init(struct hif_node_st *hif_node);
int zt_hif_msg_ack_wait(struct hif_node_st *hif_node, int timeout);
void zt_hif_msg_ack_post(struct hif_node_st *hif_node);
int zt_hif_ctrl_write(struct hif_node_st *hif_node, unsigned int addr, void *data, int write_size);
int zt_hif_ctrl_read(struct hif_node_st *hif_node, unsigned int addr, void *buf, int read_size);
int zt_hif_dev_init(struct hif_node_st *hif_node);
int zt_hif_dev_exit(struct hif_node_st *hif_node);

#endif // __ZT_HIF_H__
