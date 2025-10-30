#include "zt_errorno.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_bt_hci_def.h"
#include "zt_os_mem.h"
#include "zt_log.h"

struct zt_btserial_data {
    CRITICAL_SECTION lock;            // Windows临界区对象
    HANDLE event_ready;               // 事件就绪信号
    bool waiting_for_event;
    uint8_t expected_event;
    size_t event_length;
    bool event_received;
};

static struct zt_btserial_data g_btserial_data;

static void zt_btserial_evt_process(struct hif_uart_mngt* uart_mngt, uint8_t *event_buf, size_t event_len)
{
    uint8_t event_type = *event_buf;
    struct zt_btserial_data *data = (struct zt_btserial_data*)uart_mngt->pridata;

    EnterCriticalSection(&data->lock);
    // 检查是否是主线程等待的事件
    if (data->waiting_for_event && data->expected_event == event_type) {
        data->event_length = event_len;
        data->event_received = true;
        data->waiting_for_event = false;
        memcpy(uart_mngt->rd_buf, event_buf, event_len);
        // 通知主线程事件已接收
        SetEvent(data->event_ready);
        ztop_log_dbg("Sends an expected event signal");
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
        ztop_log_err("  >> Unknown event type");
        break;
    }
}

int zt_bt_serial_process(struct hif_node_st *hif_node, uint8_t *actual_buf, int actual_length)
{
    int r, i;
    struct hif_uart_mngt* uart_mngt;
    uint8_t hci_type;
    uint8_t *frame_buf = actual_buf + HCI_TYPE_LEN;
    int frame_len = actual_length - HCI_TYPE_LEN;

    uart_mngt = &hif_node->u.uart;
    hci_type = *actual_buf;
    ztop_log_dbg("Received: Hci_ype = 0x%x, Actual_Length = %d", hci_type, actual_length);
    switch (hci_type) {
        case HCI_ACLDATA_PKT:
            break;
        case HCI_SCODATA_PKT:
            break;
        case HCI_EVENT_PKT:
            zt_btserial_evt_process(uart_mngt, frame_buf, frame_len);
            break;
        default :
            ztop_log_err("ERROR Type = 0x%x recive", hci_type);
            return -ERR_PROTONOSUPPORT;
    }

    return 0;
}

int zt_btserial_send_hci_cmd_with_event(struct hif_node_st* hif_node,
    uint16_t op_code, uint8_t* payload, uint8_t payload_len,
    uint8_t event_type, uint8_t* event, uint32_t* event_len)
{
    struct hif_uart_mngt *uart_mngt = &hif_node->u.uart;
    struct zt_btserial_data* data = (struct zt_btserial_data*)uart_mngt->pridata;
    uint8_t cmd_packet[HCI_MAX_EVENT_SIZE] = { 0 };
    uint32_t wait_result;
    uint32_t write_len;
    uint32_t cur_pos = 0;
    size_t send_len;
    int hci_rst = 0;
    int ret;

    ztop_log_info("==> Send command: opcode = 0x%X, payload length = %d", op_code, payload_len);
    send_len = payload_len + HCI_COMMAND_HDR_SIZE + HCI_TYPE_LEN;
    cmd_packet[cur_pos++] = HCI_COMMAND_PKT;
    cmd_packet[cur_pos++] = op_code & 0xFF; // 操作码低字节
    cmd_packet[cur_pos++] = (op_code >> 8) & 0xFF; // 操作码高字节
    cmd_packet[cur_pos++] = payload_len;

    if (payload_len > 0 && payload != NULL) {
        memcpy(cmd_packet + cur_pos, payload, payload_len);
    }

    ret = uart_mngt->send_data(uart_mngt, cmd_packet, send_len, &write_len);
    if (ret < 0) {
        ztop_log_err("Command sent failed: %d", ret);
        return ret;
    }

    if (write_len != (uint32_t)send_len) {
        ztop_log_err("The command is sent incompletely: %zu bytes", sizeof(cmd_packet));
        return -ERR_IO;
    }

    ztop_log_dbg("The command was sent successfully");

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
        ztop_log_err("Wait for the event to time out");
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        ret = -ERR_TIMEDOUT;
        goto send_hci_cmd_exit;
    }
    else if (wait_result != WAIT_OBJECT_0) {
        ztop_log_err("Waiting for event error: 0x%08lX", wait_result);
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        ret = -ERR_NOPROTOOPT;
        goto send_hci_cmd_exit;
    }

    // 5. 检查是否接收到有效事件
    if (!data->event_received || !data->event_length) {
        ztop_log_err("The event received status is incorrect");
        data->waiting_for_event = false;
        LeaveCriticalSection(&data->lock);
        ret = -ERR_IO;
        goto send_hci_cmd_exit;
    }

    switch (event_type) {
    case HCI_COMMAND_COMPLETE_EVENT:
        hci_rst = uart_mngt->rd_buf[HCI_EVT_CMD_CMPL_STATUS_RET_BYTE];
        break;
    case HCI_COMMAND_STATUS_EVENT:
        break;
    default:
        break;
    }

    if (hci_rst != 0x00) {
        ztop_log_err("zt_btusb_send_hci_cmd_with_event, ERROR: hci_rtn %d", hci_rst);
        ret = -ERR_IO;
        goto send_hci_cmd_exit;
    }

    if (event && event_len) {
        // 6. 复制事件数据到输出缓冲区
        memcpy(event, uart_mngt->rd_buf, data->event_length);
        *event_len = data->event_length;
    }

    data->waiting_for_event = false;
    data->event_received = false;

    LeaveCriticalSection(&data->lock);

    ztop_log_info("<== Event Received (Code = 0x%X, Length = %d)", event_type, data->event_length);
    return 0;
send_hci_cmd_exit:
    return ret;
}

int zt_btserial_init(struct hif_uart_mngt *uart_mngt)
{
    uart_mngt->rd_size = HCI_MAX_FRAME_SIZE;
    uart_mngt->rd_buf = (uint8_t*)zt_kmalloc(uart_mngt->rd_size);
    uart_mngt->wr_size = HCI_MAX_FRAME_SIZE;
    uart_mngt->wr_buf = (uint8_t*)zt_kmalloc(uart_mngt->wr_size);

    InitializeCriticalSection(&g_btserial_data.lock);
    g_btserial_data.event_ready = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (g_btserial_data.event_ready == NULL) {
        ztop_log_err("Failed to create event object: %d", GetLastError());
        return -ERR_NOMEM;
    }

    g_btserial_data.waiting_for_event = false;
    g_btserial_data.event_received = false;
    uart_mngt->pridata = &g_btserial_data;
    return 0;
}

void zt_btserial_deinit(struct hif_uart_mngt *uart_mngt)
{
    // 清理同步对象
    CloseHandle(g_btserial_data.event_ready);
    DeleteCriticalSection(&g_btserial_data.lock);

    if (uart_mngt->rd_buf) {
        zt_kfree(uart_mngt->rd_buf);
    }

    if (uart_mngt->wr_buf) {
        zt_kfree(uart_mngt->wr_buf);
    }
}


