// SPDX-License-Identifier: GPL-2.0-only
/*
 * firmware download
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */
#include <stdint.h>
#include <stdbool.h>
#include "zt_types.h"
#include "zt_hif.h"
#include "hif_io.h"
#include "zt_os_file.h"
#include "zt_os_mem.h"
#include "zt_log.h"
#include "zt9611_desc.h"
#include "ztop_misc.h"

#pragma pack(1)
struct fw_file_header {
	uint16_t magic_number;
	uint16_t reserved;
	uint32_t firmware_type;
	uint8_t  firmware_num;
};

struct fw_header {
	uint8_t firmware_seq;
	uint16_t firmware_flag;
	uint32_t version;
	uint32_t load_addr;
	uint32_t length;
	uint32_t offset;
};

struct rom_firmware_version {
	uint8_t  state;
	uint16_t protocol_version;
	uint32_t rom_version;
};

struct firmware_download_start {
	uint32_t firmware_addr;
	uint32_t offset;
	uint16_t length;
	uint8_t  reserved;
	uint8_t  data[];
};

struct firmware_download_last {
	uint32_t firmware_addr;
	uint16_t checksum;
	uint32_t offset;
	uint16_t length;
	uint8_t  reserved[3];
	uint8_t  data[];
};

struct firmware_download_ack {
	uint32_t firmware_addr;
	uint16_t status;
};

struct firmware_run_info {
	uint32_t firmware_addr;
	uint32_t firmware_len;
	uint16_t firmware_flag;
	uint8_t  firmware_seq;
};
#pragma pack()

/* firmware struct */
struct firmware_info {
	uint32_t load_addr;
	uint32_t length;
	uint8_t  *data;
};

#define FIRMWARE_HEADER_SIZE        sizeof(struct fw_header)

#if defined(_MSC_VER) || defined(_MSC_EXTENSIONS)
  #define DELTA_EPOCH_IN_MICROSECS  11644473600000000Ui64
#else
  #define DELTA_EPOCH_IN_MICROSECS  11644473600000000ULL
#endif
struct timezone
{
  int  tz_minuteswest; /* minutes W of Greenwich */
  int  tz_dsttime;     /* type of dst correction */
};

int zt_gettimeofday(struct timeval *tv, struct timezone *tz)
{
  FILETIME ft;
  unsigned __int64 tmpres = 0;
  static int tzflag;

  if (NULL != tv)
  {
    GetSystemTimeAsFileTime(&ft);

    tmpres |= ft.dwHighDateTime;
    tmpres <<= 32;
    tmpres |= ft.dwLowDateTime;

    /*converting file time to unix epoch*/
    tmpres -= DELTA_EPOCH_IN_MICROSECS;
    tmpres /= 10;  /*convert into microseconds*/
    tv->tv_sec = (long)(tmpres / 1000000UL);
    tv->tv_usec = (long)(tmpres % 1000000UL);
  }

  if (NULL != tz)
  {
    if (!tzflag)
    {
	  _tzset();
      tzflag++;
    }
	tz->tz_minuteswest = _timezone / 60;
    tz->tz_dsttime = _daylight;
  }

  return 0;
}

static uint64_t get_current_time_ms(void)
{
	struct timeval tv;

    zt_gettimeofday(&tv, NULL);
	// ת��Ϊ����
	uint64_t time_in_mill =
		(tv.tv_sec * 1000) + (tv.tv_usec / 1000);

	return time_in_mill;
}

static int zt9612_firmware_download(struct hif_node_st *hif_node, struct firmware_info *firmware_info)
{
#define FIRMWARE_BUFFER_SIZE           1024
#define FIRMWARE_DOWNLOAD_START_HEADER_SIZE  sizeof(struct firmware_download_start)
#define FIRMWARE_DOWNLOAD_LAST_HEADER_SIZE   sizeof(struct firmware_download_last)
#define FIRMWARE_BLOCK_SIZE            ((FIRMWARE_BUFFER_SIZE - PROTOCOL_BASE_HEADER_SIZE - FIRMWARE_DOWNLOAD_LAST_HEADER_SIZE - 1) & 0xFFFFFFFE)
	uint16_t checksum = 0;
	uint32_t align_len, remain_size, block_num;
	uint32_t send_len, offset_size;
	int i;
	uint8_t *alloc_buffer;
	uint8_t *use_buffer;
	struct protocol_base *protocol_base;
	struct firmware_download_start *firmware_start;
	struct firmware_download_last  *firmware_last;
	struct firmware_download_ack   *firmware_ack;

	ztop_log_dbg("firmware download length is %d", firmware_info->length);

	align_len = ZT_RND4(firmware_info->length);
	block_num = align_len / FIRMWARE_BLOCK_SIZE;
	if (align_len % FIRMWARE_BLOCK_SIZE)
		block_num += 1;

	/* alloc memory for xmit firmware */
	alloc_buffer = zt_kzalloc(FIRMWARE_BUFFER_SIZE + 4);
	if (alloc_buffer == NULL) {
		ztop_log_err("[%s]:no memory for download firmware", __func__);
		return -1;
	}
	use_buffer = (uint8_t *) ZT_RND4((size_t)(alloc_buffer));

	ztop_log_info("fw_download block size is %u, block number is %u", (uint32_t)FIRMWARE_BLOCK_SIZE, block_num);
	zt_hif_bulk_fw_init(hif_node);

	remain_size = align_len;
	offset_size = 0;
	/* send firmware first and middle packet, but the last packet */
	for (i = 0; i < (block_num - 1); i++) {
		protocol_base = (struct protocol_base *)use_buffer;
		protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
		protocol_base->len = cpu_to_le16(FIRMWARE_DOWNLOAD_START_HEADER_SIZE + FIRMWARE_BLOCK_SIZE + 1);
		protocol_base->reserved = 0;
		protocol_base->type = ZTOP_PKT_TYPE_FW;

		protocol_base->data[0] = 0x02;
		firmware_start = (struct firmware_download_start *)(&protocol_base->data[1]);
		firmware_start->firmware_addr = firmware_info->load_addr;
		firmware_start->offset = cpu_to_le32(offset_size);
		firmware_start->length = cpu_to_le16(FIRMWARE_BLOCK_SIZE);
		memcpy(firmware_start->data, &firmware_info->data[offset_size], FIRMWARE_BLOCK_SIZE);

		send_len = PROTOCOL_BASE_HEADER_SIZE + FIRMWARE_DOWNLOAD_START_HEADER_SIZE + 1 + FIRMWARE_BLOCK_SIZE;

		if (zt_hif_io_write_data(hif_node, use_buffer, send_len, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
			ztop_log_err("bulk download firmware error");
			zt_kfree(alloc_buffer);
			return -1;
		}

        if (hif_node->hif_dev.hif_type == HIF_UART) {
            Sleep(1); // uart must delay 1ms for block
        }

		offset_size += FIRMWARE_BLOCK_SIZE;
		remain_size -= FIRMWARE_BLOCK_SIZE;
	}

	/* send firmware the last packet */
	ztop_log_info("fw_download last block,  size is %d", remain_size);
	protocol_base = (struct protocol_base *)use_buffer;
	protocol_base->head = cpu_to_le32(ZT_PROTOCOL_HEAD_WLAN_MAGIC);
	protocol_base->len = cpu_to_le16(FIRMWARE_DOWNLOAD_LAST_HEADER_SIZE + remain_size + 1);
	protocol_base->reserved = 0;
	protocol_base->type = ZTOP_PKT_TYPE_FW;

	protocol_base->data[0] = 0x03;
	firmware_last = (struct firmware_download_last *)(&protocol_base->data[1]);
	firmware_last->firmware_addr = firmware_info->load_addr;
	firmware_last->offset = cpu_to_le32(offset_size);
	firmware_last->length = cpu_to_le16((uint16_t)remain_size);
	checksum = zt_io_checksum(firmware_info->data, align_len, 0);
	firmware_last->checksum = cpu_to_le16(checksum);
	memcpy(firmware_last->data, &firmware_info->data[offset_size], remain_size);

	send_len = PROTOCOL_BASE_HEADER_SIZE + FIRMWARE_DOWNLOAD_LAST_HEADER_SIZE + 1 + remain_size;

	if (zt_hif_io_write_data(hif_node, use_buffer, send_len, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
		ztop_log_err("bulk download firmware error");
		zt_kfree(alloc_buffer);
		return -1;
	}

	ztop_log_info("firmware checksum is 0x%04x", firmware_last->checksum);

	zt_kfree(alloc_buffer);

	if (zt_hif_bulk_fw_wait(hif_node, HIF_BULK_MSG_TIMEOUT) == 0) {
		ztop_log_err("bulk access fw read timeout");
		return -1;
	}

	use_buffer = hif_node->fw_buffer;
	if (use_buffer[0] != 0x04) {
		ztop_log_err("download firmware ack cmd error");
		return -1;
	}
	firmware_ack = (struct firmware_download_ack *)(&use_buffer[1]);
	if (firmware_ack->firmware_addr != firmware_info->load_addr) {
		ztop_log_err("download firmware ack is not this process");
		return -1;
	}

	if (firmware_ack->status == 1) {
		ztop_log_err("download firmware checksum error");
		return -1;
	} else if (firmware_ack->status == 2) {
		ztop_log_err("download firmware content error");
		return -1;
	}

	return 0;
}

static int zt9612_firmware_run(struct hif_node_st *hif_node, struct firmware_run_info *firmware_run_info, uint8_t num)
{
	uint16_t len;
	uint8_t *buffer;

	len = sizeof(struct firmware_run_info) * num + 1;
	buffer = zt_kzalloc(len);
	if (buffer == NULL) {
		ztop_log_err("no memory for firmware run");
		return -1;
	}

	buffer[0] = num;
	memcpy(&buffer[1], firmware_run_info,  sizeof(struct firmware_run_info) * num);
	zt_hif_boot_write(hif_node, 0x05, 0x00, buffer, len, NULL, 0);
	zt_kfree(buffer);
	ztop_log_info("wlan firmware start to run!");

	return 0;
}

static inline int zt9612_load_firmware(struct hif_node_st *hif_node, int (*firmware_download)(struct hif_node_st *hif_node, struct firmware_info *firmware_info))
{
	uint8_t  run_num;
	uint16_t value16;
	uint32_t value32;
	int i, ret;
	uint32_t time_start, time_end;
	uint32_t pos, head_pos;
	struct rom_firmware_version rom_verison;
	struct fw_file_header fw_file_header;
	struct fw_header fw_header;
	struct firmware_info firmware_info;
	struct firmware_run_info *firmware_run_info = NULL;
	zt_file *file = NULL;

	hif_node->fw_state = ZTOP_FW_DOWNLOAD_LOADING;
	/* check rom firmware version */
	ret = zt_hif_boot_write(hif_node, 0x00, 0x01, NULL, 0, (void *)&rom_verison, sizeof(rom_verison));
	if (ret < 0)
		return -1;

	if (rom_verison.state) {
		ztop_log_warn("It is running app now, no need to download firmware");
		hif_node->fw_state = ZTOP_FW_DOWNLOAD_FINISH;
		return 0;
	}

	value16 = le16_to_cpu(rom_verison.protocol_version);
	ztop_log_info("ROM firmware support protocol version:V%d.%d", (value16 >> 8) & 0xFF, value16 & 0xFF);
	value32 = le32_to_cpu(rom_verison.rom_version);
	ztop_log_info("ROM firmware version:V%d.%d.%d.%d", (value32 >> 24) & 0xFF, (value32 >> 16) & 0xFF, (value32 >> 8) & 0xFF, (value32 & 0xFF));

	time_start = get_current_time_ms();

	/* start to download firmware */
	file = zt_os_file_open(hif_node->fw_dir);
	if (file == NULL) {
		ztop_log_err("[%s]:Can't open the firmware file", __func__);
		return -1;
	}

	pos = 0;
	ret = zt_os_file_read(file, pos, (uint8_t *)&fw_file_header,
						sizeof(fw_file_header));
	if (ret < sizeof(fw_file_header)) {
		ztop_log_err("[%s]:error, read fw_file_header, firmware is too small", __func__);
		goto __load_firmware_exit;
	}

	fw_file_header.magic_number = le16_to_cpu(fw_file_header.magic_number);
	fw_file_header.firmware_type = le32_to_cpu(fw_file_header.firmware_type);
	if ((fw_file_header.magic_number != 0x545A) ||
		(fw_file_header.firmware_type != 0x9612)) {
		ztop_log_err("firmware format error, magic:0x%04x, type:0x%08x",
			  fw_file_header.magic_number, fw_file_header.firmware_type);
		goto __load_firmware_exit;
	}

	if (fw_file_header.firmware_num < 1) {
		ztop_log_err("firmware num error, must be bigger than 0");
		zt_os_file_close(file);
		return -1;
	}

	firmware_run_info = zt_kzalloc(sizeof(struct firmware_run_info) * fw_file_header.firmware_num);
	if (firmware_run_info == NULL) {
		ztop_log_err("no memory for firmware run info");
		goto __load_firmware_exit;
	}

	run_num = 0;
	pos += sizeof(fw_file_header);
	head_pos = pos;
	for (i = 0; i < fw_file_header.firmware_num; i++) {
		ret = zt_os_file_read(file, head_pos + FIRMWARE_HEADER_SIZE * i, (uint8_t *)&fw_header,
						sizeof(fw_header));
		if (ret < sizeof(fw_header)) {
			ztop_log_err("[%s]:error, read fw_header, firmware is too small", __func__);
			goto __load_firmware_exit;
		}

        // if (hif_node->hif_dev.hif_type == HIF_UART &&
        if (fw_header.firmware_seq != hif_node->hif_dev.firmware_type) {
            ztop_log_warn("Specify to load %s FW and skip %s fw loading",
                          (hif_node->hif_dev.firmware_type ? "BT" : "WIFI"),
                          (fw_header.firmware_seq ? "BT" : "WIFI"));
            continue;
        }

		value32 = le32_to_cpu(fw_header.version);
		firmware_info.load_addr = fw_header.load_addr;
		firmware_info.length = le32_to_cpu(fw_header.length);
		pos = le32_to_cpu(fw_header.offset);
		ztop_log_info("Firmware[%d] version: V%d.%d.%d.%d, length is %d", fw_header.firmware_seq,
			  (value32 >> 24) & 0xFF, (value32 >> 16) & 0xFF, (value32 >> 8) & 0xFF, (value32 & 0xFF), firmware_info.length);

		if (!(le16_to_cpu(fw_header.firmware_flag) & ZT_BIT(15))) {
			firmware_run_info[run_num].firmware_addr = fw_header.load_addr;
			firmware_run_info[run_num].firmware_len = fw_header.length;
			firmware_run_info[run_num].firmware_flag = fw_header.firmware_flag;
			firmware_run_info[run_num].firmware_seq = fw_header.firmware_seq;
			run_num++;
		}

		firmware_info.data = zt_kmalloc(firmware_info.length + 4);
		if (firmware_info.data == NULL) {
			ztop_log_err("[%s]:no memory for download firmware[%d]", __func__, fw_header.firmware_seq);
			goto __load_firmware_exit;
		}

		ret = zt_os_file_read(file, pos, (uint8_t *)firmware_info.data, firmware_info.length);
		if (ret < firmware_info.length) {
			ztop_log_err("[%s]:error, read firmware[%d] error, firmware file is too small", __func__, fw_header.firmware_seq);
			goto __load_firmware_exit;
		}

		if (firmware_download(hif_node, &firmware_info) < 0) {
			ztop_log_err("[%s]:download firmware[%d] failed", __func__, fw_header.firmware_seq);
			goto __load_firmware_exit;
		}

		ztop_log_info("download firmware[%d] ok", fw_header.firmware_seq);
		zt_kfree(firmware_info.data);
	}
	zt_os_file_close(file);

	time_end = get_current_time_ms();

	ztop_log_info("fw download elapsed: %d ms", time_end - time_start);

	zt_hif_bulk_cmd_init(hif_node);
	zt9612_firmware_run(hif_node, firmware_run_info, run_num);

	hif_node->fw_state = ZTOP_FW_DOWNLOAD_FINISH;

	if (zt_hif_wait_fw_finish(hif_node) < 0) {
		ztop_log_err("[%s]:firmware run error, can't wait for fw finish msg", __func__);
		goto __load_firmware_exit;
	}

	zt_kfree(firmware_run_info);

	ztop_log_info("firmware start to run ok!");
	return 0;

__load_firmware_exit:
	hif_node->fw_state = ZTOP_FW_DOWNLOAD_INIT;
	if (firmware_run_info != NULL)
		zt_kfree(firmware_run_info);
	if (file != NULL)
		zt_os_file_close(file);

	return -1;
}

int set_fw_ram_addr(struct hif_node_st *hif_node, uint32_t fw_addr);
int run_lmac_fw(struct hif_node_st *hif_node);
int zt9611_wait_wifi_dfeclk_enable(struct hif_node_st *hif_node, uint32_t timeout_ms);
int zt9611_get_rf_version(struct hif_node_st *hif_node, uint32_t *ver);
int zt9611_get_mdm_phycfg(struct hif_node_st *hif_node, uint32_t *mdm);
int zt9611_get_agc_load_version(struct hif_node_st *hif_node, uint32_t rf,
                                         uint32_t *clkctrl_addr, uint8_t *ver);
int zt9611_stop_agc_fsm(struct hif_node_st *hif_node, uint32_t agc, uint32_t *agc_ctl,
                              uint32_t* mem_clk, uint8_t agc_ver, uint32_t clkctrl_addr);
int zt9611_start_agc_fsm(struct hif_node_st *hif_node, uint32_t agc, uint32_t agc_ctl,
                                uint32_t mem_clk, uint8_t agc_ver, uint32_t clkctrl_addr);
int zt9611_check_agc_status(struct hif_node_st *hif_node, uint8_t agc_ver);

int run_bt_fw(struct hif_node_st *hif_node);
int sideroad_txd_send_check(struct hif_node_st *hif_node);

static uint16_t chksum_u16(uint8_t* data, uint32_t len)
{
    uint32_t loop;
    uint16_t *u16Ptr = (uint16_t*)data;
    uint32_t index;
    uint16_t checksum = 0;

    loop = len / 2;
    for (index = 0; index < loop; index++)
        checksum ^= le16_to_cpu(*(u16Ptr + index));

    return checksum;
}

static void fw_block_msg_txd_pre(struct hif_node_st *hif_node, uint8_t* buf, uint16_t pld_len,
                                        uint16_t chksum, uint8_t is_first, uint8_t is_last)
{
    struct zt9611_sideroad_txd* srd_txd = NULL;

    srd_txd = (struct zt9611_sideroad_txd*)buf;
    srd_txd->data_type = ZTOP_OLD_PKT_TYPE_FW; /* 9611 listv200 is old pkt type */
    srd_txd->fw_index = 0;
    srd_txd->hwseq_en = 1;
    srd_txd->pkt_len = pld_len;

    if (is_first) {
        srd_txd->fw_sop = 1;
    }
    if (is_last) {
        srd_txd->fw_eop = 1;
    }
    srd_txd->checksum = chksum_u16(buf, sizeof(*srd_txd) - 2); /* 2:chhsum size */;
}

static int zt9611_write_firmware(struct hif_node_st *hif_node, uint8_t *fw_buf, uint32_t len)
{
    int i, ret;
    uint32_t align_len, block_cnt, remain_len;
    uint32_t total_send_fw_len, cur_send_fw_len, cur_send_buf_len;
    uint16_t checksum;
    uint8_t* alloc_buf = NULL;

    align_len = ZT_RND4(len);
    /* a head is required for every transmission */
    block_cnt = align_len / FW_BLOCK_SIZE;
    if (align_len % FW_BLOCK_SIZE) {
        block_cnt++;
    }
    ztop_log_dbg("fw length is %d", len);

    alloc_buf = zt_kmalloc(TRANSFER_BLOCK_SIZE + 4);
    if (alloc_buf == NULL) {
        ztop_log_err("can not alloc memmory[size:%u] for download firmware", TRANSFER_BLOCK_SIZE + 4);
        return -1;
    }
    //ZTOP_ASSERT(((uintptr_t)alloc_buf & 0x3) == 0);

    remain_len = align_len;
    total_send_fw_len = 0;

    ret = 0;
    ztop_log_dbg("fw block number is %u", block_cnt);

    for(i = 0; i < block_cnt; i++) {
        memset(alloc_buf, 0, ZT9611_SIDEROAD_RXD_LENGTH);
        if (remain_len > FW_BLOCK_SIZE) {
            cur_send_fw_len = FW_BLOCK_SIZE;
        } else {
            cur_send_fw_len = remain_len;
        }
        /* TODO: LE & BE!!!! */
        memcpy(alloc_buf + TXDESC_SIZE_SIDEROAD, fw_buf + total_send_fw_len, cur_send_fw_len);
        cur_send_buf_len = TXDESC_SIZE_SIDEROAD + cur_send_fw_len;
        /* set for fw payload checksum */
        if (i == (block_cnt - 1)) {
            checksum = chksum_u16(fw_buf, align_len);
            *(uint32_t*)(alloc_buf + cur_send_buf_len) = checksum;   /* TODO: 32bit for checksum? */
            ztop_log_dbg("my checksum is %#x, fw_len=%u", checksum, align_len);
            cur_send_fw_len += TXDESC_PACK_LEN;
            cur_send_buf_len += TXDESC_PACK_LEN;
        }
        fw_block_msg_txd_pre(hif_node, alloc_buf, cur_send_fw_len, checksum, (i == 0), (i == (block_cnt - 1)));

        //print_hex_dump("PUT_DATA", alloc_buf, 128);
        /* tx */
        if (sideroad_txd_send_check(hif_node) < 0) {
            ztop_log_err("bulk download firmware error");
            zt_kfree(alloc_buf);
            return -1;
        }
        if (zt_hif_io_write_data(hif_node, alloc_buf, cur_send_buf_len, CMD_QUEUE_INX, NULL, NULL, NULL) < 0) {
            ztop_log_err("bulk download firmware error");
            zt_kfree(alloc_buf);
            return -1;
        }
        total_send_fw_len += cur_send_fw_len;
        remain_len -= cur_send_fw_len;
    }

    zt_kfree(alloc_buf);
    zt_hif_bulk_cmd_init(hif_node);
    if (zt_hif_bulk_fw_wait(hif_node, HIF_BULK_FW_FINISH_TIMEOUT) == 0) {
        ztop_log_err("bulk access cmd wait fw finish timeout");
        ret = -1;
    }

    return ret;
}

int zt9611_load_firmware(struct hif_node_st *hif_node)
{
#define ZT9611_WLAN_TEXT_LOAD_ADDR       0x20030000
#define ZT9611_WLAN_DATA_LOAD_ADDR       0x20050000
#define ZT9611_AGC_BIN_LOAD_ADDR         0x28c0a000
#define ZT9611_BT_TEXT_LOAD_ADDR         0x22040000
#define ZT9611_BT_DATA_LOAD_ADDR         0x22090000

    struct fw_file_header fw_file_header;
    struct fw_header fw_header;
    uint32_t pos, head_pos;
    uint32_t time_start, time_end;
    zt_file *file = NULL;
    uint8_t *w_buf = NULL;
    int ret, i;

    uint32_t rf, agc, clkctrl_addr;
    uint8_t agc_ver;
    uint32_t agc_ctrl, mem_clk;

    time_start = get_current_time_ms();

    /* start to download firmware */
    file = zt_os_file_open(hif_node->fw_dir);
    if (file == NULL) {
        ztop_log_err("[%s]:Can't open the firmware file", __func__);
        return -1;
    }
    pos = 0;
    ret = zt_os_file_read(file, pos, (uint8_t *)&fw_file_header, sizeof(fw_file_header));
    if (ret < sizeof(fw_file_header)) {
        ztop_log_err("[%s]:error, read fw_file_header, firmware is too small", __func__);
        return -1;
    }

    pos += sizeof(fw_file_header);
    /* switch to wf */
    zt_hci2ahb_switch(hif_node, 0);

    if (fw_file_header.firmware_type == 0x9611) {
        ztop_log_info("start dowanload fw", __func__);
        for (i = 0; i < fw_file_header.firmware_num; i++) {
            ret = zt_os_file_read(file, pos, (uint8_t *)&fw_header, sizeof(fw_header));
            if (ret < sizeof(fw_file_header)) {
                ztop_log_err("[%s]:error, read fw_file_header, firmware is too small", __func__);
                zt_os_file_close(file);
                return -1;
            }
            pos += sizeof(fw_header);
            ztop_log_info("download buff offset :0x%x length: 0x%x to loadaddr :0x%x",
                          fw_header.offset, fw_header.length, fw_header.load_addr);
            w_buf = zt_kmalloc(fw_header.length + 4);
            if (!w_buf) {
                ztop_log_err("no memory alloc, i = %d", i);
                zt_os_file_close(file);
                return -1;
            }
            ret = zt_os_file_read(file, fw_header.offset, w_buf, fw_header.length);
            if (ret < fw_header.length) {
                ztop_log_err("[%s]:error, read firmware[%d] error, firmware file is too small", __func__, fw_header.firmware_seq);
                zt_os_file_close(file);
                zt_kfree(w_buf);
                return -1;
            }

            set_fw_ram_addr(hif_node, fw_header.load_addr);
            if (zt9611_write_firmware(hif_node, w_buf, fw_header.length) < 0) {
                ztop_log_err("[%s]:error, firmware load fail", __func__);
                zt_os_file_close(file);
                zt_kfree(w_buf);
                return -1;
            }
            zt_kfree(w_buf);

            if (i == 1) {
                ztop_log_info("run wlan fw");
                run_lmac_fw(hif_node);

                /* enable dfe480M */
                zt9611_wait_wifi_dfeclk_enable(hif_node, 10);
                /* ------------------------------get agc info and stop agc fsm------------------- */
                if (zt9611_get_mdm_phycfg(hif_node, &rf) != 0) {
                    ztop_log_err("get mdm phy cfg fail, when load agc");
                    return -1;
                }
                ztop_log_info("rf version: %u", rf);
                switch (rf) {
                    case MDM_PHY_CONFIG_TRIDENT:
                        agc = AGC_RWNXAGCCNTL_ADDR;
                        break;
                    case MDM_PHY_CONFIG_ELMA:
                    case MDM_PHY_CONFIG_KARST:
                        agc = RIU_RWNXAGCCNTL_ADDR;
                        break;
                    default:
                        ztop_log_err("agc value set fail!!!");
                        return -1;
                }

                ztop_log_dbg("agc_ctrl_Reg:%#x", SYS_ADDR_TO_WIFI6(agc));

                if (zt9611_get_agc_load_version(hif_node, rf, &clkctrl_addr, &agc_ver) != 0) {
                    ztop_log_err("get agc load version fail");
                    return -1;
                }
                ztop_log_info("agc_version:%#x", agc_ver);
                ztop_log_dbg("stop agc fsm +++");
                zt9611_stop_agc_fsm(hif_node, agc, &agc_ctrl, &mem_clk, agc_ver, clkctrl_addr);
            } else if (i == 2) {
                /* AGC BIN load ok, start agc fsm */
                if (zt9611_check_agc_status(hif_node, agc_ver) != 0) {
                    ztop_log_err("check agc status fail");
                    return -1;
                }
                ztop_log_dbg("start agc fsm ---");
                zt9611_start_agc_fsm(hif_node, agc, agc_ctrl, mem_clk, agc_ver, clkctrl_addr);

                /* switch to bt */
                zt_hci2ahb_switch(hif_node, 1);
            } else if (i == 4) {
                ztop_log_info("run bt fw");
                run_bt_fw(hif_node);
            }
        }
    }

    /* switch to wf */
    zt_hci2ahb_switch(hif_node, 0);
    zt_os_file_close(file);
    time_end = get_current_time_ms();

    ztop_log_info("fw download elapsed: %d ms", time_end - time_start);
    return 0;
}

int zt9612_common_load_firmware(struct hif_node_st *hif_node)
{
	return zt9612_load_firmware(hif_node, zt9612_firmware_download);
}


