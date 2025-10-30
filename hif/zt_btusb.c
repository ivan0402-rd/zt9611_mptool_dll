#include "libusb.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_usb.h"
#include "zt_btusb.h"
#include "zt_bt_hci_def.h"
#include "zt_os_mem.h"
#include "zt_log.h"

struct zt_btusb_data {
    CRITICAL_SECTION lock;            // Windows临界区对象
    HANDLE event_ready;               // 事件就绪信号
    bool waiting_for_event;
    uint8_t expected_event;
    size_t event_length;
    bool event_received;
};

static struct zt_btusb_data g_btusb_data;

int zt_btusb_intfs_parse(struct hif_bt_intf* bt_intfs, const struct libusb_interface_descriptor* interface_desc)
{
    int i;
    const struct libusb_endpoint_descriptor* endpoint_desc;
    uint8_t bt_isoc_intf_num = 0;
    ztop_log_info("parse bt interface...");

    if ((interface_desc->bInterfaceClass != 0xE0) ||
        (interface_desc->bInterfaceSubClass != 0x01) ||
        (interface_desc->bInterfaceProtocol != 0x01)) {
        ztop_log_info("not bt interface");
        return 1;
    }

    if (!bt_intfs) {
        ztop_log_err("bt_intfs NULL");
        return -1;
    }

    for (i = 0; i < interface_desc->bNumEndpoints; i++) {
        endpoint_desc = &interface_desc->endpoint[i];
        if (usb_endpoint_xfer_int(endpoint_desc)) {
            bt_intfs->bt_interface_number = interface_desc->bInterfaceNumber;
            bt_intfs->bt_alternate_setting = interface_desc->bAlternateSetting;
        }
        else if (usb_endpoint_xfer_isoc(endpoint_desc)) {
            bt_isoc_intf_num = interface_desc->bInterfaceNumber;
            bt_intfs->bt_isoc_interface_number = interface_desc->bInterfaceNumber;
            bt_intfs->bt_isoc_alternate_setting = interface_desc->bAlternateSetting;
        }

        if (!bt_intfs->intr_ep && usb_endpoint_is_int_in(endpoint_desc)) {
            bt_intfs->intr_ep = endpoint_desc;
            continue;
        }

        if (!bt_intfs->bulk_tx_ep && usb_endpoint_is_bulk_out(endpoint_desc)) {
            bt_intfs->bulk_tx_ep = endpoint_desc;
            continue;
        }

        if (!bt_intfs->bulk_rx_ep && usb_endpoint_is_bulk_in(endpoint_desc)) {
            bt_intfs->bulk_rx_ep = endpoint_desc;
            continue;
        }

        if (!bt_intfs->isoc_tx_ep && usb_endpoint_is_isoc_out(endpoint_desc)) {
            bt_intfs->isoc_tx_ep = endpoint_desc;
            continue;
        }

        if (!bt_intfs->isoc_rx_ep && usb_endpoint_is_isoc_in(endpoint_desc)) {
            bt_intfs->isoc_rx_ep = endpoint_desc;
            continue;
        }
    }

    if (bt_isoc_intf_num) {
        if (!bt_intfs->isoc_tx_ep || !bt_intfs->isoc_rx_ep) {
            ztop_log_err("invalid bt isoc descriptors");
            return -19;
        }
    }
    else {
        if (!bt_intfs->intr_ep || !bt_intfs->bulk_tx_ep || !bt_intfs->bulk_rx_ep) {
            ztop_log_err("invalid bt intr descriptors");
            return -19;
        }
    }


    ztop_log_info("parse bt interface successful");
    return 0;
}

static void __stdcall zt_btusb_read_transfer_cb(struct libusb_transfer* transfer)
{
    int r, i;
    int actual_length;
    uint8_t* buffer;
    struct hif_node_st* hif_node;
    struct hif_usb_mngt* usb_mngt;
    struct hif_bt_intf* bt_intfs;
    struct zt_btusb_data* data;
    uint8_t event_type;

    if (transfer->status != LIBUSB_TRANSFER_COMPLETED) {
        ztop_log_warn("an error occur at libusb rx");
        return;
    }

    actual_length = transfer->actual_length;
    hif_node = (struct hif_node_st*)transfer->user_data;
    usb_mngt = &hif_node->u.usb;
    bt_intfs = &usb_mngt->bt_intfs;
    data = (struct zt_btusb_data*)bt_intfs->pridata;
    buffer = (uint8_t*)transfer->buffer;
    printf("INTR DATA: ");
    for (i = 0; i < actual_length; i++) {
        printf("0x%x ", buffer[i]);
    }
    printf("\n");
    event_type = bt_intfs->intr_rx_buf[HCI_EVT_CMD_EVT_CODE];
    ztop_log_info("[Event Thread] Received: Type = 0x%x, Length = %d", event_type, actual_length);

    EnterCriticalSection(&data->lock);

    // 检查是否是主线程等待的事件
    if (data->waiting_for_event && data->expected_event == event_type) {
        data->event_length = actual_length;
        data->event_received = true;
        data->waiting_for_event = false;

        // 通知主线程事件已接收
        SetEvent(data->event_ready);
        ztop_log_info("[Event Thread] sends an expected event signal");
    }

    LeaveCriticalSection(&data->lock);

    // 处理所有事件
    switch (event_type) {
    case HCI_COMMAND_COMPLETE_EVENT:
        ztop_log_info("  >> Command completion event");
        break;
    case HCI_COMMAND_STATUS_EVENT:
        ztop_log_info("  >> Command status events");
        break;
    case HCI_INQUIRY_RESULT_EVENT:
        ztop_log_info("  >> Finding outcome events");
        break;
    default:
        ztop_log_info("  >> Unknown event type");
        break;
    }

    transfer->actual_length = 0;
    r = libusb_submit_transfer(transfer);
    if (r < 0) {
        ztop_log_err("[%s]:libusb read request error", __func__);
        return;
    }
}

int zt_btusb_read_request(struct hif_node_st* hif_node)
{
    int r;
    struct hif_usb_mngt* usb_mngt = &hif_node->u.usb;
    struct hif_bt_intf* bt_intfs = &usb_mngt->bt_intfs;

    // 1. 检查设备状态
    if (usb_mngt->libusb_device == NULL) {
        ztop_log_err("设备句柄无效\n");
        return LIBUSB_ERROR_NO_DEVICE;
    }

    // 2. 检查端点是否有效
    if (bt_intfs->intr_ep == NULL) {
        ztop_log_err("中断端点未设置\n");
        return LIBUSB_ERROR_NOT_FOUND;
    }

    // 3. 确保传输结构已分配
    if (bt_intfs->intr_rx_transfer == NULL) {
        ztop_log_err("传输结构未分配\n");
        return LIBUSB_ERROR_INVALID_PARAM;
    }

    // 4. 重置传输状态
    libusb_fill_interrupt_transfer(
        bt_intfs->intr_rx_transfer,
        usb_mngt->libusb_device,
        bt_intfs->intr_ep->bEndpointAddress,
        bt_intfs->intr_rx_buf,
        bt_intfs->intr_ep->wMaxPacketSize,
        zt_btusb_read_transfer_cb,
        hif_node,
        0  // 超时时间 (0=无限)
    );

    // 5. 提交传输
    r = libusb_submit_transfer(bt_intfs->intr_rx_transfer);
    if (r < 0) {
        const char* error_name = libusb_error_name(r);
        ztop_log_err("libusb submit fail: %s (%d)", error_name, r);
        return r;
    }

    ztop_log_info("bluetooth intr tran start\n");
    return 0;

}

int zt_btusb_read_stop(struct hif_node_st* hif_node)
{
    int i;
    struct hif_usb_mngt* usb_mngt = &hif_node->u.usb;
    struct hif_bt_intf* bt_intfs = &usb_mngt->bt_intfs;

    libusb_cancel_transfer(bt_intfs->intr_rx_transfer);

    return 0;
}

int zt_btusb_send_hci_cmd_with_event(struct hif_node_st* hif_node,
    uint16_t op_code, uint8_t* payload, uint8_t payload_len,
    uint8_t event_type, uint8_t* event, uint32_t* event_len)
{
    struct hif_usb_mngt* usb_mngt = &hif_node->u.usb;
    struct hif_bt_intf* bt_intfs = &usb_mngt->bt_intfs;
    struct zt_btusb_data* data = (struct zt_btusb_data*)bt_intfs->pridata;
    uint8_t cmd_packet[HCI_MAX_EVENT_SIZE] = { 0 };
    DWORD wait_result;
    size_t send_len;
    uint32_t cur_pos = 0;
    int hci_rst = 0;
    int r = LIBUSB_SUCCESS;

    ztop_log_info("==> Send command: opcode = 0x%X, load length = %d", op_code, payload_len);

    send_len = payload_len + HCI_COMMAND_HDR_SIZE;
    // 1. 构建HCI命令包
    // HCI命令包格式:
    //   [0] = op_code低字节
    //   [1] = op_code高字节
    //   [2] = payload长度
    //   [3..] = payload数据

    cmd_packet[cur_pos++] = op_code & 0xFF; // 操作码低字节
    cmd_packet[cur_pos++] = (op_code >> 8) & 0xFF; // 操作码高字节
    cmd_packet[cur_pos++] = payload_len;

    if (payload_len > 0 && payload != NULL) {
        memcpy(cmd_packet + cur_pos, payload, payload_len);
    }

    // 2. 发送控制传输 (同步)
    r = libusb_control_transfer(usb_mngt->libusb_device,
        LIBUSB_REQUEST_TYPE_CLASS,
        LIBUSB_REQUEST_GET_STATUS,
        0,
        0,
        cmd_packet,
        cpu_to_le16(send_len),
        HCI_COMMAND_TIMEOUT);
    if (r < 0) {
        ztop_log_err("Command sent failed: %s", libusb_error_name(r));
        return r;
    }

    if (r != (int)send_len) {
        ztop_log_err("The command is sent incompletely: %d/%zu bytes", r, sizeof(cmd_packet));
        r = LIBUSB_ERROR_IO;
        goto send_hci_cmd_exit;
    }

    ztop_log_info("The command was sent successfully");

    EnterCriticalSection(&data->lock);

    // 3. 设置事件等待状态
    data->waiting_for_event = true;
    data->expected_event = event_type;
    data->event_received = false;
    ResetEvent(data->event_ready); // 重置事件信号

    LeaveCriticalSection(&data->lock);

    // 4. 等待事件信号 (带超时)
    wait_result = WaitForSingleObject(data->event_ready, HCI_COMMAND_TIMEOUT);

    EnterCriticalSection(&data->lock);

    if (wait_result == WAIT_TIMEOUT) {
        ztop_log_info("Wait for the event to time out");
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        r = LIBUSB_ERROR_TIMEOUT;
        goto send_hci_cmd_exit;
    }
    else if (wait_result != WAIT_OBJECT_0) {
        ztop_log_err("Waiting for event error: 0x%08lX", wait_result);
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        r = LIBUSB_ERROR_OTHER;
        goto send_hci_cmd_exit;
    }

    // 5. 检查是否接收到有效事件
    if (!data->event_received || !data->event_length) {
        ztop_log_err("The event received status is incorrect");
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        r = LIBUSB_ERROR_IO;
        goto send_hci_cmd_exit;
    }

    switch (event_type) {
    case HCI_COMMAND_COMPLETE_EVENT:
        hci_rst = bt_intfs->intr_rx_buf[HCI_EVT_CMD_CMPL_STATUS_RET_BYTE];
        break;
    case HCI_COMMAND_STATUS_EVENT:
        break;
    default:
        break;
    }

    if (hci_rst != 0x00) {
        ztop_log_err("zt_btusb_send_hci_cmd_with_event, ERROR: hci_rtn %d", hci_rst);
        r = LIBUSB_ERROR_IO;
        goto send_hci_cmd_exit;
    }

    if (event && event_len) {
        // 6. 复制事件数据到输出缓冲区
        memcpy(event, bt_intfs->intr_rx_buf, data->event_length);
        *event_len = data->event_length;
    }

    data->waiting_for_event = false;
    data->event_received = false;

    LeaveCriticalSection(&data->lock);

    ztop_log_info("<== Event Received (Type = 0x%X, Length = %d)\n", event_type, data->event_length);
    return LIBUSB_SUCCESS;
send_hci_cmd_exit:
    return r;
}


int zt_btusb_init(struct hif_bt_intf* bt_intfs)
{
    int err;

    if (!bt_intfs) {
        ztop_log_err("wf_intfs NULL");
        return -1;
    }

    bt_intfs->intr_rx_transfer = libusb_alloc_transfer(0);
    bt_intfs->bulk_rx_transfer = libusb_alloc_transfer(0);

    bt_intfs->intr_rx_size = HCI_MAX_EVENT_SIZE;
    bt_intfs->intr_rx_buf = (uint8_t*)zt_kmalloc(bt_intfs->intr_rx_size);
    bt_intfs->bulk_rx_size = HCI_MAX_FRAME_SIZE;
    bt_intfs->bulk_rx_buf = (uint8_t*)zt_kmalloc(bt_intfs->bulk_rx_size);
    bt_intfs->pridata = &g_btusb_data;

    InitializeCriticalSection(&g_btusb_data.lock);
    g_btusb_data.event_ready = CreateEvent(NULL, FALSE, FALSE, NULL);

    if (g_btusb_data.event_ready == NULL) {
        ztop_log_err("Failed to create event object: %d", GetLastError());
        err = LIBUSB_ERROR_NO_MEM;
        goto btusb_create_event_fail;
    }

    g_btusb_data.waiting_for_event = false;
    g_btusb_data.event_received = false;
    return 0;

btusb_create_event_fail:
    DeleteCriticalSection(&g_btusb_data.lock);

    if (bt_intfs->intr_rx_transfer) {
        libusb_free_transfer(bt_intfs->intr_rx_transfer);
    }

    if (bt_intfs->bulk_rx_transfer) {
        libusb_free_transfer(bt_intfs->bulk_rx_transfer);
    }

    if (bt_intfs->intr_rx_buf) {
        zt_kfree(bt_intfs->intr_rx_buf);
    }

    if (bt_intfs->bulk_rx_buf) {
        zt_kfree(bt_intfs->bulk_rx_buf);
    }
    return err;
}

void zt_btusb_deinit(struct hif_bt_intf* bt_intfs)
{
    // 清理同步对象
    CloseHandle(g_btusb_data.event_ready);
    DeleteCriticalSection(&g_btusb_data.lock);

    if (bt_intfs->intr_rx_transfer) {
        libusb_free_transfer(bt_intfs->intr_rx_transfer);
    }

    if (bt_intfs->bulk_rx_transfer) {
        libusb_free_transfer(bt_intfs->bulk_rx_transfer);
    }

    if (bt_intfs->intr_rx_buf) {
        zt_kfree(bt_intfs->intr_rx_buf);
    }

    if (bt_intfs->bulk_rx_buf) {
        zt_kfree(bt_intfs->bulk_rx_buf);
    }
}

