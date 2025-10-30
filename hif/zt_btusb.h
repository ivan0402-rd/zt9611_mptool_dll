#ifndef __ZT_BTUSB_H__
#define __ZT_BTUSB_H__

#include <stdint.h>
#include <stdbool.h>

#define HCI_COMMAND_TIMEOUT         2000

struct hif_bt_intf {
    uint8_t bt_interface_number;
    uint8_t bt_alternate_setting;
    uint8_t bt_isoc_interface_number;
    uint8_t bt_isoc_alternate_setting;
    const struct libusb_endpoint_descriptor *intr_ep;
    const struct libusb_endpoint_descriptor *bulk_tx_ep;
    const struct libusb_endpoint_descriptor *bulk_rx_ep;
    const struct libusb_endpoint_descriptor *isoc_tx_ep;
    const struct libusb_endpoint_descriptor *isoc_rx_ep;

    struct libusb_transfer *intr_rx_transfer;
    struct libusb_transfer *bulk_rx_transfer;

    uint8_t *intr_rx_buf;
    size_t intr_rx_size;
    uint8_t *bulk_rx_buf;
    size_t bulk_rx_size;

    void *pridata;
};

int zt_btusb_read_request(struct hif_node_st *hif_node);
int zt_btusb_read_stop(struct hif_node_st *hif_node);
int zt_btusb_send_hci_cmd_with_event(struct hif_node_st *hif_node,
                    uint16_t op_code, uint8_t *payload, uint8_t payload_len,
                    uint8_t event_type, uint8_t *event, uint32_t *event_len);
int zt_btusb_intfs_parse(struct hif_bt_intf *bt_intfs, const struct libusb_interface_descriptor *interface_desc);
int zt_btusb_init(struct hif_bt_intf *bt_intfs);
void zt_btusb_deinit(struct hif_bt_intf *bt_intfs);


#endif
