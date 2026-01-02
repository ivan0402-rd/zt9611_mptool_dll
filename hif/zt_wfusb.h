#ifndef __ZT_WFUSB_H__
#define __ZT_WFUSB_H__

#include <stdint.h>
#include <stdbool.h>
//#include "zt_hif.h"

#define HIF_TX_QUEUE_NUM 7

struct hif_wf_intf {
    uint8_t in_endp_num;
    uint8_t out_endp_num;
    uint8_t in_endp;
    uint8_t out_endp[4];
    uint8_t wifi_interface_number;
    uint8_t wifi_alternate_setting;

    uint8_t pipe_endp_in;
    uint8_t pipe_endp_out[HIF_TX_QUEUE_NUM];

#define ZT_LIBUSB_RX_TRANSFER_NUM   1
#define ZT_LIBUSB_RX_BUFFER_LEN     2048
    struct libusb_transfer *rx_transfer[ZT_LIBUSB_RX_TRANSFER_NUM];
    uint8_t *rx_buffer[ZT_LIBUSB_RX_TRANSFER_NUM];
};

int zt_wfusb_read_request(struct hif_node_st *hif_node);
int zt_wfusb_read_stop(struct hif_node_st *hif_node);
int zt_wfusb_write(struct hif_node_st *hif_node, unsigned int addr, char *data, int datalen);
int zt_wfusb_intf_parse(struct hif_wf_intf *wf_intfs, const struct libusb_interface_descriptor *interface_desc);
int zt_wfusb_init(struct hif_wf_intf *wf_intfs);
void zt_wfusb_deinit(struct hif_wf_intf *wf_intfs);
int zt_wfusb_async_write(struct hif_node_st* hif_node, unsigned int addr, char* data, int datalen);
#endif
