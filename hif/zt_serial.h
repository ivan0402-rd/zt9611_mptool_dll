#ifndef __ZT_SERIAL_H__
#define __ZT_SERIAL_H__

#define MSG_THREAD_EXIT        (WM_USER + 100)
#define MSG_SERIAL_SEND        (MSG_THREAD_EXIT + 1)

enum thread_state {
    THREAD_IN_CREATE,
    THREAD_IN_RUNNING,
    THREAD_IN_EXIT
};

struct hif_uart_mngt;

typedef int (*win_serial_trans_func)(struct hif_uart_mngt *, uint8_t *, uint32_t, unsigned long *);

enum flow_ctrl {
    GET_RTS_CTRL,
    SET_RTS_CTRL,
    GET_CTS_CTRL
};

enum serial_flag_offset {
    SERIAL_INIT_FIRST,
    SERIAL_RELEASE
};

struct hif_uart_mngt {
    char *com_port;
    HANDLE com_handle;
    HANDLE rd_handle;
    long unsigned int rd_handle_id;
    HANDLE wr_handle;
    long unsigned int wr_handle_id;
    win_serial_trans_func send_data;
    win_serial_trans_func recv_data;
    uint8_t *rd_buf;
    uint32_t rd_size;
    uint32_t rd_len;
    uint8_t *wr_buf;
    uint32_t wr_size;
    uint32_t wr_len;

    void *pridata;
};

void win_serial_set_flag_bit(enum serial_flag_offset offset);
void win_serial_clr_flag_bit(enum serial_flag_offset offset);
int win_serial_get_flag_bit(enum serial_flag_offset offset);

void win_serial_set_rts(struct hif_uart_mngt *serial, uint32_t rts_ctrl);
int win_serial_get_cts(struct hif_uart_mngt *serial);
void win_serial_release(struct hif_uart_mngt *serial);

struct hif_node_ops* _zt_uart_node_ops_get(void);


#endif

