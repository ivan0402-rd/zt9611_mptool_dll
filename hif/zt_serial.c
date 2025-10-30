#include <stdint.h>
#include <stdbool.h>
#include <Windows.h>
#include "ztop_mp.h"
#include "zt_errorno.h"
#include "zt_types.h"
#include "zt_os_mem.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_log.h"
#include "zt_wfserial.h"
#include "zt_btserial.h"

#define SERIAL_PORT_SIZE        40
#define SERIAL_BUF_SIZE         8192

static uint32_t g_serial_flag;

void win_serial_set_flag_bit(enum serial_flag_offset offset)
{
    g_serial_flag |= ZT_BIT(offset);
}

void win_serial_clr_flag_bit(enum serial_flag_offset offset)
{
    g_serial_flag &= ~(ZT_BIT(offset));
}

int win_serial_get_flag_bit(enum serial_flag_offset offset)
{
    return ((g_serial_flag & ZT_BIT(offset)) >> offset);
}

static int win_serial_send_data(struct hif_uart_mngt *serial, uint8_t *buf, uint32_t len, unsigned long *data)
{
    DWORD wr_bytes;
    OVERLAPPED os_writer = {0};
    os_writer.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    if (os_writer.hEvent == NULL) {
        ztop_log_err("Error creating overlapped event.");
        return -1;
    }

    if (!WriteFile(serial->com_handle, buf, len, &wr_bytes, &os_writer)) {
        if (GetLastError() != ERROR_IO_PENDING) {  // write not delayed?
            ztop_log_err("Error in communications.");
            return -1;
        }

        // Wait for write to complete
        if (WaitForSingleObject(os_writer.hEvent, INFINITE) == WAIT_OBJECT_0) {
            if (!GetOverlappedResult(serial->com_handle, &os_writer, &wr_bytes, FALSE)) {
                ztop_log_err("Error in overlapped writing.");
                return -1;
            }
        }
    }
    ResetEvent(os_writer.hEvent);

    if (data) {
        *data = wr_bytes;
    }
    CloseHandle(os_writer.hEvent);
    return 0;
}

static int zt_serial_write(struct hif_node_st *hif_node, unsigned int addr, char *data, int datalen)
{
    struct hif_uart_mngt *uart_mngt = &hif_node->u.uart;

    return win_serial_send_data(uart_mngt, data, datalen, NULL);
}

static int win_serial_receive_data(struct hif_uart_mngt *serial, uint8_t *buf,
                                   uint32_t len, unsigned long *data)
{
    DWORD rd_bytes = 0;
    OVERLAPPED os_reader = {0};
    os_reader.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    DWORD timeout_ms = 1000;

    if (os_reader.hEvent == NULL) {
        ztop_log_err("Error creating overlapped event.");
        return -1;
    }

    if (!ReadFile(serial->com_handle, buf, len, &rd_bytes, &os_reader)) {
        if (GetLastError() != ERROR_IO_PENDING) {
            ztop_log_err("Error in communications.");
            CloseHandle(os_reader.hEvent);
            return -1;
        }

        // Wait for the read to complete
        DWORD wait_result = WaitForSingleObject(os_reader.hEvent, timeout_ms);
        if (wait_result == WAIT_TIMEOUT) {
            ztop_log_err("Read timeout.");
            CancelIo(serial->com_handle);
            CloseHandle(os_reader.hEvent);
            return -1;
        } else if (wait_result == WAIT_OBJECT_0) {
            if (!GetOverlappedResult(serial->com_handle, &os_reader, &rd_bytes, FALSE)) {
                ztop_log_err("Error in overlapped reading.");
                CloseHandle(os_reader.hEvent);
                return -1;
            }
        }
    }

    // int i;
    // std_out_log("recv buf: { ");
    // for (i = 0; i < rd_bytes; i++) {
    //     std_out_log("0x%x ", buf[i]);
    // }
    // std_out_log("}\n");
    if (data)
        *data = rd_bytes;

    CloseHandle(os_reader.hEvent);
    return 0;
}

int zt_serial_read(struct hif_node_st *hif_node, unsigned int addr, char *data, int datalen)
{
    struct hif_uart_mngt *uart_mngt = &hif_node->u.uart;

    return win_serial_receive_data(uart_mngt, data, datalen, NULL);
}

static int win_serial_open_port(struct hif_uart_mngt *serial, int baudrate, int bytesize, int stopbits, int parity)
{
    DCB dcbSerialParams = {0};
    COMMTIMEOUTS comm_timeouts;
    int ret = 0;

    if (!serial) {
        ztop_log_err("open serial fail, invalid argument");
        return -ERR_INVAL;
    }

    serial->com_handle = INVALID_HANDLE_VALUE;

    // open serial port
    serial->com_handle = CreateFile(serial->com_port,
                                GENERIC_READ | GENERIC_WRITE, //Read/Write
                                0,            // No Sharing
                                NULL,         // No Security
                                OPEN_EXISTING,// Open existing port only
                                FILE_FLAG_OVERLAPPED, // Non Overlapped I/O
                                NULL);        // Null for Comm Devices

    if (INVALID_HANDLE_VALUE == serial->com_handle) {
        ztop_log_err("CreateFile fail");
        ret = -ERR_NODEV;
    }

    // Configure serial port parameters
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(serial->com_handle, &dcbSerialParams)) {
        printf("GetCommState failed\n");
        goto serial_open_port_fail;
    }

    dcbSerialParams.BaudRate = baudrate;
    dcbSerialParams.ByteSize = bytesize; // def 8
    dcbSerialParams.StopBits = stopbits; // ONESTOPBIT
    dcbSerialParams.Parity   = parity; // NOPARITY
    dcbSerialParams.fDtrControl = DTR_CONTROL_ENABLE;
    dcbSerialParams.fRtsControl = RTS_CONTROL_ENABLE;

    if (!SetCommState(serial->com_handle, &dcbSerialParams)) {
        printf("SetCommState failed\n");
        goto serial_open_port_fail;
    }

    // Set the read and write cache size
    if (!SetupComm(serial->com_handle, SERIAL_BUF_SIZE, SERIAL_BUF_SIZE)) {
        ztop_log_err("SetupComm fail");
        ret = -ERR_AGAIN;
        goto serial_open_port_fail;
    }

    PurgeComm(serial->com_handle, PURGE_RXCLEAR | PURGE_TXCLEAR);

    // Set read and write timeouts
    comm_timeouts.ReadIntervalTimeout = 1;           // Read interval timeout
    comm_timeouts.ReadTotalTimeoutConstant = 50;     // Read time constant
    comm_timeouts.ReadTotalTimeoutMultiplier = 0;    // Reading time factor
    comm_timeouts.WriteTotalTimeoutConstant = 50;    // Write time constant
    comm_timeouts.WriteTotalTimeoutMultiplier = 0;   // Write time factor
    if (!SetCommTimeouts(serial->com_handle, &comm_timeouts)) {
        ztop_log_err("SetCommTimeouts fail");
        ret = -ERR_AGAIN;
        goto serial_open_port_fail;
    }

    return ret;

serial_open_port_fail :
    CloseHandle(serial->com_handle);
    return ret;
}


void win_serial_memory_all_free(struct hif_uart_mngt *serial)
{
    if (!serial) {
        return;
    }

    if (serial->com_port) {
        zt_kfree(serial->com_port);
    }
}

static DWORD WINAPI serial_read_thread_function(LPVOID param)
{
    int actual_length;
    struct hif_node_st *hif_node;
    uint8_t r_buf[SERIAL_BUF_SIZE] = {0};
    unsigned long len = 0;
    struct hif_uart_mngt *serial = (struct hif_uart_mngt *)param;
    hif_node = CONTAINING_RECORD(serial, struct hif_node_st, u.uart);
    MSG msg;

    // Temporary buffer used to accumulate data read multiple times
    uint8_t frame_buf[SERIAL_BUF_SIZE] = {0};
    int frame_pos = 0;
    DWORD last_rx_tick = 0;  // The timestamp of the most recently received data
    COMSTAT comStat;
    DWORD errors;
    uint32_t *head_mgic = NULL;

    ztop_log_dbg("read serial thread start");

    while (1) {
        // Check for exit signals
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == MSG_THREAD_EXIT) {
                ztop_log_info("exit serial read thread");
                return 0;
            }
        }

        ClearCommError(serial->com_handle, &errors, &comStat);

        DWORD now = GetTickCount();

        if (comStat.cbInQue > 0) {
            memset(r_buf, 0, SERIAL_BUF_SIZE);
            // Read when there is new data
            if (serial->recv_data(serial, r_buf, SERIAL_BUF_SIZE, &len) == 0 && len > 0) {
                memcpy(&frame_buf[frame_pos], r_buf, len);
                frame_pos += len;
                last_rx_tick = now;
            }
        } else {
            // No data, check whether timeout has occurred
            if (frame_pos > 0 && (now - last_rx_tick) >= 5) {
                // If there is no new data for more than 5ms, a frame is considered to be completed.
                actual_length = frame_pos;
                head_mgic = frame_buf;
                if (hif_node->hif_dev.firmware_type == FIRMWARE_TYPE_WIFI_ONLY) {
                    zt_wifi_serial_process(hif_node, frame_buf, actual_length);
                } else if (hif_node->hif_dev.firmware_type == FIRMWARE_TYPE_BT_ONLY) {
                    if (*head_mgic == le32_to_cpu(ZT_PROTOCOL_HEAD_WLAN_MAGIC)) {
                        zt_wifi_serial_process(hif_node, frame_buf, actual_length);
                    } else {
                        zt_bt_serial_process(hif_node, frame_buf, actual_length);
                    }
                } else {
                    ztop_log_err("ERROR Firmware type");
                }

                // reset buffer
                frame_pos = 0;
                memset(frame_buf, 0, SERIAL_BUF_SIZE);
            }
        }
    }

    return 0;
}

/*static DWORD WINAPI serial_write_thread_function(LPVOID param)
{
    uint8_t w_buf[SERIAL_BUF_SIZE] = {0};
    struct hif_uart_mngt *serial = (struct hif_uart_mngt *)param;
    MSG msg;

    while (1) {
        if (GetMessage(&msg, NULL, 0, 0)) {
            if (msg.message == MSG_THREAD_EXIT) {
                ztop_log_info("exit serial write thread");

                return 0;
            } else if (msg.message == MSG_SERIAL_SEND) {
                memcpy(w_buf, serial->wr_buf, serial->wr_len);
                ztop_log_info("serial->wr_len = %d", serial->wr_len);
                serial->send_data(serial, w_buf, serial->wr_len, NULL);
            }
        }
    }

    return 0;
}*/

void win_serial_set_rts(struct hif_uart_mngt *serial, uint32_t rts_ctrl)
{
    if (rts_ctrl) {
        EscapeCommFunction(serial->com_handle, SETRTS);
        ztop_log_info("RTS flow control pull high");
    } else {
        EscapeCommFunction(serial->com_handle, CLRRTS);
        ztop_log_info("RTS flow control pull low");
    }
}

int win_serial_get_cts(struct hif_uart_mngt *serial)
{
    long unsigned int modem_status = 0;

    if (GetCommModemStatus(serial->com_handle, &modem_status)) {
        if (modem_status & MS_CTS_ON) {
            ztop_log_info("CTS is ON");
        } else {
            ztop_log_info("CTS is OFF");
        }
    } else {
        ztop_log_err("Error getting modem status\n");
        return -1;
    }

    return 0;
}


void win_serial_release(struct hif_uart_mngt *serial)
{
    if (!serial) {
        return;
    }

    if (!win_serial_get_flag_bit(SERIAL_RELEASE)) {
        return;
    }

    ztop_log_info("waiting thread exit...");
    WaitForSingleObject(serial->rd_handle, INFINITE);
    CloseHandle(serial->rd_handle);

    //WaitForSingleObject(serial->wr_handle, INFINITE);
    //CloseHandle(serial->wr_handle);

    CloseHandle(serial->com_handle);
    win_serial_memory_all_free(serial);

    ztop_log_info("release win serial ok");
}

static int win_serial_config(struct hif_uart_mngt *serial, int com_idx, int baudrate,
                                   int bytesize, int stopbits, int parity)
{
    int ret;

    if (!win_serial_get_flag_bit(SERIAL_INIT_FIRST)) {
        win_serial_set_flag_bit(SERIAL_INIT_FIRST);
    } else if (win_serial_get_flag_bit(SERIAL_INIT_FIRST)) {
        ztop_log_err("error run in here");
        return -ERR_NODEV;
    }

    serial->com_port = zt_kmalloc(SERIAL_PORT_SIZE);
    wsprintf(serial->com_port, TEXT("\\\\.\\COM%d"), com_idx);

    ret= win_serial_open_port(serial, baudrate, bytesize, stopbits, parity);
    if (ret) {
        ztop_log_err("open serial fail, ret = %d", ret);
        goto config_fail;
    }

    serial->send_data = win_serial_send_data;
    serial->recv_data = win_serial_receive_data;

    serial->rd_handle = CreateThread(NULL, 0, serial_read_thread_function, serial, 0, &serial->rd_handle_id);
    if (!serial->rd_handle) {
        ztop_log_err("create rd thread fail");
        goto config_fail;
    }

    /*serial->wr_handle = CreateThread(NULL, 0, serial_write_thread_function, serial, 0, &serial->wr_handle_id);
    if (!serial->rd_handle) {
        ztop_log_err("create wr thread fail");
        PostThreadMessage(serial->rd_handle_id, MSG_THREAD_EXIT, 0, 0);
        WaitForSingleObject(serial->rd_handle, INFINITE);
        CloseHandle(serial->rd_handle);
        goto config_fail;
    }*/

    ztop_log_info("create win serial ok!");
    return 0;

config_fail:
    win_serial_memory_all_free(serial);
    return -ERR_NODEV;
}

static int __zt_uart_init(struct hif_node_st *hif_node)
{
    struct hif_device *hif_dev = &hif_node->hif_dev;
    struct hif_uart_mngt *uart_mngt = &hif_node->u.uart;
    int ret;

    zt_btserial_init(uart_mngt);

    ret = win_serial_config(uart_mngt, hif_dev->com_idx, hif_dev->baudrate,
                            hif_dev->bytesize, hif_dev->stopbits, hif_dev->parity);
    if (ret < 0) {
        ztop_log_err("uart init fail");
    }
    return ret;
}

static int __zt_uart_exit(struct hif_node_st *hif_node)
{
    struct hif_uart_mngt *uart_mngt = &hif_node->u.uart;
    PostThreadMessage(uart_mngt->rd_handle_id, MSG_THREAD_EXIT, 0, 0);
    //PostThreadMessage(uart_mngt->wr_handle, MSG_THREAD_EXIT, 0, 0);
    win_serial_set_flag_bit(SERIAL_RELEASE);
    win_serial_release(uart_mngt);
    zt_btserial_deinit(uart_mngt);
    return 0;
}

static struct hif_node_ops zt_uart_node_ops = {
    .hif_wf_data_write          = zt_serial_write,
    .hif_init                   = __zt_uart_init,
    .hif_exit                   = __zt_uart_exit,
};

struct hif_node_ops *_zt_uart_node_ops_get(void)
{
    return &zt_uart_node_ops;
}


