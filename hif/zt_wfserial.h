#ifndef __ZT_WFSERIAL_H__
#define __ZT_WFSERIAL_H__



int zt_wifi_serial_process(struct hif_node_st * hif_node, uint8_t *frame_buf, int actual_length);
int zt_wifi_open_fw_frame_pkt_send(struct hif_node_st *hif_node);
int zt_wifi_close_fw_frame_pkt_send(struct hif_node_st *hif_node);


#endif
