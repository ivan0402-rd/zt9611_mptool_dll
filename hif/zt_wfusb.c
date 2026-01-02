#include "libusb.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_wfusb.h"
#include "zt_os_mem.h"
#include "zt_log.h"
#include "zt9611_desc.h"

static void zt9612_usb_read_cb(struct hif_node_st *hif_node, struct libusb_transfer *transfer)
{
    int r;
    int actual_length;
	uint8_t *buffer;
	struct protocol_base *protocol_base;

	if (transfer->status != LIBUSB_TRANSFER_COMPLETED) {
	   ztop_log_warn("an error occur at libusb rx");
       return;
	}

	actual_length = transfer->actual_length;
	hif_node = (struct hif_node_st *)transfer->user_data;

	protocol_base = (struct protocol_base *)transfer->buffer;
	if (protocol_base->head != le32_to_cpu(ZT_PROTOCOL_HEAD_WLAN_MAGIC)) {
		ztop_log_warn("[%s]:recv wrong header data, error!!!", __func__);
		goto __usb_read_next;
	}

	if (actual_length < (PROTOCOL_BASE_HEADER_SIZE + protocol_base->len)) {
		ztop_log_warn("[%s]:usb recv too small frame, len=%d", __func__, actual_length);
		if (actual_length == 0) {
			ztop_log_warn("[%s]:usb recv a zero length frame", __func__);
			return;
		}

		goto __usb_read_next;
	}

	switch (protocol_base->type) {
	case ZTOP_PKT_TYPE_FRAME:
		ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
		ZT_STATISTICS_INC(hif_node->recv_data_cnt);
		break;
	case ZTOP_PKT_TYPE_CMD:
		ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
		ZT_STATISTICS_INC(hif_node->recv_cmd_cnt);
		hif_cmd_recv_handler(hif_node, protocol_base->data, protocol_base->len);
		break;
	case ZTOP_PKT_TYPE_FW:
		zt_hif_bulk_fw_post(hif_node, protocol_base->data, protocol_base->len);
		break;
	default:
		ztop_log_info("libusb read unknown type packet");
		break;
	}

__usb_read_next:
    transfer->actual_length = 0;
	r = libusb_submit_transfer(transfer);
	if (r < 0) {
		ztop_log_err("[%s]:libusb read request error", __func__);
		return;
	}
}

static enum ztop_pkt_type zt9611_get_rx_pkt_type(const uint8_t *rxd)
{
    enum old_pkt_type old_type;
    struct zt9611_sideroad_rxd* siderd = (struct zt9611_sideroad_rxd*)rxd;
    struct zt9611_rxd* data_rxd = (struct zt9611_rxd*)rxd;

    if (data_rxd->unique_pattern == RX_UNIQUE_PATTERN) {
        /* wifi data */
        old_type = ZTOP_OLD_PKT_TYPE_FRAME;
    } else {
        old_type = siderd->data_type;
    }
    return ztop_pkt_type_old_to_new(old_type);
}

static uint16_t ztop_get_rx_pkt_len(const uint8_t *rxd)
{
    struct zt9611_sideroad_rxd* siderd = (struct zt9611_sideroad_rxd*)rxd;
    struct zt9611_rxd* data_rxd = (struct zt9611_rxd*)rxd;

    if (data_rxd->unique_pattern == RX_UNIQUE_PATTERN) {
        return data_rxd->packet_length;
    }
    return siderd->pkt_len;
}

static int zt9611_check_rcv_fw_rsp(uint8_t* data, uint16_t len)
{
    uint32_t pkt_len;
    uint8_t status;
    uint16_t val;
    uint32_t back_len = RXDESC_OFFSET_NEW + RXDESC_PACK_LEN;

    if (len != back_len) {
        ztop_log_err("recv fw rsp length err, rx_len:%u, expected:%u", len, back_len);
        return -1;
    }
    pkt_len = ztop_get_rx_pkt_len(data);
    ztop_log_dbg("--- rcv data:%p, len:%u, pkt_len:%u ---", data, len, pkt_len);
    if (pkt_len != RXDESC_PACK_LEN) {
        ztop_log_err("recv fw rsp pkt length err, pkt_len:%u, expected:%u", pkt_len, RXDESC_PACK_LEN);
        return -1;
    }
    status = *(uint8_t*)(data + 16);
    if (status) {
        ztop_log_err("bulk download firmware status error");
        val = *(uint16_t*)(data + 18);
        ztop_log_dbg("read checksum is 0x%04x", val);
        if (status == 0x01) {
            ztop_log_err("bulk download firmware txd checksum error");
        } else if (status ==0x02) {
            ztop_log_err("bulk download firmware fw checksum error");
        } else if (status ==0x03) {
            ztop_log_err("bulk download firmware fw & txd checksum error");
        }
        return -1;
    }
    return 0;
}

static void zt9611_usb_read_cb(struct hif_node_st *hif_node, struct libusb_transfer *transfer)
{
    int r;
    int actual_length;
    uint8_t *buffer;
    enum ztop_pkt_type pkt_type;

    if (transfer->status != LIBUSB_TRANSFER_COMPLETED) {
       ztop_log_warn("an error occur at libusb rx");
       return;
    }

    hif_node = (struct hif_node_st *)transfer->user_data;
    actual_length = transfer->actual_length;

    pkt_type = zt9611_get_rx_pkt_type(transfer->buffer);

    switch (pkt_type) {
    case ZTOP_PKT_TYPE_FRAME:
        ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
        ZT_STATISTICS_INC(hif_node->recv_data_cnt);
        break;
    case ZTOP_PKT_TYPE_CMD:
        ZT_STATISTICS_INC(hif_node->recv_totol_cnt);
        ZT_STATISTICS_INC(hif_node->recv_cmd_cnt);
        rwnx_rx_cmd_msg(hif_node, transfer->buffer, actual_length);
        // 2 seconds timeout
        zt_hif_msg_ack_wait(hif_node, 2);
        break;
    case ZTOP_PKT_TYPE_FW:
        r = zt9611_check_rcv_fw_rsp(transfer->buffer, actual_length);
        if (r == 0) {
            zt_hif_bulk_fw_post(hif_node, transfer->buffer, actual_length);
        }
        break;
    default:
        ztop_log_info("libusb read unknown type packet");
        break;
    }

__usb_read_next:
    transfer->actual_length = 0;
    r = libusb_submit_transfer(transfer);
    if (r < 0) {
        ztop_log_err("[%s]:libusb read request error", __func__);
        return;
    }
}

static void __stdcall zt_wfusb_read_transfer_cb(struct libusb_transfer *transfer)
{
    struct hif_node_st *hif_node;

    hif_node = (struct hif_node_st *)transfer->user_data;
    if (hif_node->hif_dev.pid == 0x9611) {
        zt9611_usb_read_cb(hif_node, transfer);
    } else if (hif_node->hif_dev.pid == 0x9612) {
        zt9612_usb_read_cb(hif_node, transfer);
    }
}

int zt_wfusb_read_request(struct hif_node_st *hif_node)
{
    int i;
    int r;
    struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;

    for(i = 0; i < ZT_LIBUSB_RX_TRANSFER_NUM; i++) {
        libusb_fill_bulk_transfer(usb_mngt->wf_intfs.rx_transfer[i],
                usb_mngt->libusb_device,
                usb_mngt->wf_intfs.pipe_endp_in /* | LIBUSB_ENDPOINT_IN*/,
                usb_mngt->wf_intfs.rx_buffer[i], ZT_LIBUSB_RX_BUFFER_LEN, zt_wfusb_read_transfer_cb, hif_node, 0);
        r = libusb_submit_transfer(usb_mngt->wf_intfs.rx_transfer[i]);
        if (r < 0) {
            ztop_log_err("libusb read request error");
            return r;
        }
    }
    return 0;
}

int zt_wfusb_read_stop(struct hif_node_st *hif_node)
{
    int i;
    struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;
    struct hif_wf_intf *wf_intfs = &usb_mngt->wf_intfs;

    for(i = 0; i < ZT_LIBUSB_RX_TRANSFER_NUM; i++) {
        libusb_cancel_transfer(wf_intfs->rx_transfer[i]);
    }

    return 0;
}

int zt_wfusb_write(struct hif_node_st *hif_node, unsigned int addr, char *data, int datalen)
{
    int  actual_length;
    struct hif_usb_mngt *usb_mngt = &hif_node->u.usb;
    struct hif_wf_intf *wf_intfs = &usb_mngt->wf_intfs;

    //ztop_log_info("%s %d", __func__, __LINE__);
    if(LIBUSB_SUCCESS != libusb_bulk_transfer(usb_mngt->libusb_device,
            wf_intfs->pipe_endp_out[addr], (unsigned char *)data, datalen,
            &actual_length, HIF_BULK_MSG_TIMEOUT)) {
        //ztop_log_info("%s %d", __func__, __LINE__);
        return -1;
    }

    return 0;
}
//ASNYC
static void zt_wfusb_async_write_callback(struct libusb_transfer* transfer)
{
    // 這裡可以檢查傳輸狀態
    if (transfer->status != LIBUSB_TRANSFER_COMPLETED) {
        ztop_log_err("Transfer failed: %d", transfer->status);
    }

    //ztop_log_err("Write Complete!!!\n");
    // 重要：傳輸完成後，通常需要在此釋放 transfer 結構或是重複使用
    // 如果是動態分配的，記得 free
    libusb_free_transfer(transfer);
}

int zt_wfusb_async_write(struct hif_node_st* hif_node, unsigned int addr, char* data, int datalen)
{
    struct hif_usb_mngt* usb_mngt = &hif_node->u.usb;
    struct hif_wf_intf* wf_intfs = &usb_mngt->wf_intfs;
    struct libusb_transfer* transfer;
    int r;

    // 1. 配置非同步傳輸結構 (0 代表沒有額外的 iso 封包)
    transfer = libusb_alloc_transfer(0);
    if (!transfer) {
        return -1;
    }

    // 2. 填充 Bulk 傳輸參數
    libusb_fill_bulk_transfer(
        transfer,
        usb_mngt->libusb_device,        // 設備控制句柄
        wf_intfs->pipe_endp_out[addr],  // 端點地址
        (unsigned char*)data,          // 資料緩衝區
        datalen,                        // 資料長度
        zt_wfusb_async_write_callback,        // 回呼函式
        hif_node,                       // 使用者自定義資料 (user_data)
        HIF_BULK_MSG_TIMEOUT            // 超時
    );

    // [選用] 設定傳輸屬性，例如自動釋放緩衝區 (若有需要)
    // transfer->flags = LIBUSB_TRANSFER_FREE_BUFFER;

    // 3. 提交傳輸
    r = libusb_submit_transfer(transfer);
    if (r != LIBUSB_SUCCESS) {
        // 提交失敗，釋放資源
        libusb_free_transfer(transfer);
        return -1;
    }

    return 0; // 提交成功，不代表傳輸已完成，僅代表已排入排隊
}

int zt_wfusb_intf_parse(struct hif_wf_intf *wf_intfs, const struct libusb_interface_descriptor *interface_desc)
{
    int i;
    const struct libusb_endpoint_descriptor *endpoint_desc;

    ztop_log_info("parse wifi interface...");
    if((interface_desc->bInterfaceClass != 0xFF) ||
       (interface_desc->bInterfaceSubClass != 0xFF) ||
       (interface_desc->bInterfaceProtocol != 0xFF)) {
           ztop_log_info("not wifi interface");
           return 1;
    }

    if (!wf_intfs) {
        ztop_log_err("wf_intfs NULL");
        return -1;
    }

    wf_intfs->in_endp_num = 0;
    wf_intfs->out_endp_num = 0;
    wf_intfs->wifi_interface_number = interface_desc->bInterfaceNumber;
    wf_intfs->wifi_alternate_setting = interface_desc->bAlternateSetting;

    for(i = 0; i < interface_desc->bNumEndpoints; i++)  {
         endpoint_desc = &interface_desc->endpoint[i];
         if(((endpoint_desc->bEndpointAddress & 0x80) == LIBUSB_ENDPOINT_IN) &&
            ((endpoint_desc->bmAttributes & 0x03) == LIBUSB_ENDPOINT_TRANSFER_TYPE_BULK))
            {
                if(wf_intfs->in_endp_num > 0) {
                    return -2;
                }
                wf_intfs->in_endp = endpoint_desc->bEndpointAddress;
                wf_intfs->pipe_endp_in = wf_intfs->in_endp;
                wf_intfs->in_endp_num++;
            }
         else if(((endpoint_desc->bEndpointAddress & 0x80) == LIBUSB_ENDPOINT_IN) &&
            ((endpoint_desc->bmAttributes & 0x03) == LIBUSB_ENDPOINT_TRANSFER_TYPE_INTERRUPT))
            {
                 continue;
            }
        else if(((endpoint_desc->bEndpointAddress & 0x80) == LIBUSB_ENDPOINT_OUT) &&
            ((endpoint_desc->bmAttributes & 0x03) == LIBUSB_ENDPOINT_TRANSFER_TYPE_BULK))
            {
                if(wf_intfs->out_endp_num >= 4) {
                    return -2;
                }
                wf_intfs->out_endp[wf_intfs->out_endp_num] = endpoint_desc->bEndpointAddress;
                wf_intfs->out_endp_num++;
            }
    }

    /* remap pipe out */
    {
         uint8_t bcn, mgp, bkp, bep, vip, vop, cmd;

         switch(wf_intfs->out_endp_num) {
             case 1:
                bcn = 0;
                mgp = 0;
                bkp = 0;
                bep = 0;
                vip = 0;
                vop = 0;
                cmd = 0;
                break;
             case 2:
                bcn = 0;
                mgp = 0;
                bkp = 1;
                bep = 1;
                vip = 1;
                vop = 1;
                cmd = 1;
                break;
             case 3:
                bcn = 0;
                mgp = 0;
                bkp = 1;
                bep = 1;
                vip = 1;
                vop = 1;
                cmd = 2;
                break;
             case 4:
#if 0
                bcn = 0;
                mgp = 0;
                bkp = 0;
                bep = 2;
                vip = 1;
                vop = 1;
                cmd = 3;
#else
                bcn = 0;
                mgp = 0;
                bkp = 0;
                bep = 0;
                vip = 0;
                vop = 0;
                cmd = 3;
#endif
                break;
             default:
                return -2;
         }

         wf_intfs->pipe_endp_out[VO_QUEUE_INX] = wf_intfs->out_endp[vop];
         wf_intfs->pipe_endp_out[VI_QUEUE_INX] = wf_intfs->out_endp[vip];
         wf_intfs->pipe_endp_out[BE_QUEUE_INX] = wf_intfs->out_endp[bep];
         wf_intfs->pipe_endp_out[BK_QUEUE_INX] = wf_intfs->out_endp[bkp];
         wf_intfs->pipe_endp_out[BCN_QUEUE_INX] = wf_intfs->out_endp[bcn];
         wf_intfs->pipe_endp_out[MGT_QUEUE_INX] = wf_intfs->out_endp[mgp];
         wf_intfs->pipe_endp_out[CMD_QUEUE_INX] = wf_intfs->out_endp[cmd];
    }
    ztop_log_info("parse wifi interface successful");
    return 0;
}

int zt_wfusb_init(struct hif_wf_intf *wf_intfs)
{
    int i;
    int ret = 0;

    if (!wf_intfs) {
        ztop_log_err("wf_intfs NULL");
        return -1;
    }

    for(i = 0; i < ZT_LIBUSB_RX_TRANSFER_NUM; i++) {
        wf_intfs->rx_transfer[i] = libusb_alloc_transfer(0);
        if (!wf_intfs->rx_transfer[i]) {
            ztop_log_err("libusb cann't alloc rx discriptor!");
            return -1;
        }

        wf_intfs->rx_buffer[i] = (uint8_t *)zt_kmalloc(ZT_LIBUSB_RX_BUFFER_LEN);
        if(!wf_intfs->rx_buffer[i]) {
            ztop_log_err("libusb cann't alloc rx memory");
            return -1;
        }
    }

    return 0;
}

void zt_wfusb_deinit(struct hif_wf_intf *wf_intfs)
{
    int i;

    if (!wf_intfs) {
        ztop_log_err("wf_intfs NULL");
        return -1;
    }

    for (i = 0; i < ZT_LIBUSB_RX_TRANSFER_NUM; i++) {
        if (wf_intfs->rx_transfer[i]) {
        libusb_free_transfer(wf_intfs->rx_transfer[i]);
        }
        if (wf_intfs->rx_buffer[i]) {
            zt_kfree(wf_intfs->rx_buffer[i]);
        }
    }
}

