#ifndef __ZT_BTSERIAL_H__
#define __ZT_BTSERIAL_H__

int zt_bt_serial_process(struct hif_node_st *hif_node, uint8_t *raw_buf, int actual_length);
int zt_btserial_send_hci_cmd_with_event(struct hif_node_st* hif_node,
    uint16_t op_code, uint8_t* payload, uint8_t payload_len,
    uint8_t event_type, uint8_t* event, uint32_t* event_len);

int zt_btserial_init(struct hif_uart_mngt *uart_mngt);
void zt_btserial_deinit(struct hif_uart_mngt *uart_mngt);

#endif

