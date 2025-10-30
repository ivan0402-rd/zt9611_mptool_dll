// SPDX-License-Identifier: GPL-2.0-only
/*
 * device driver for zt9612
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */
#include "zt_hif.h"
#include "hif_io.h"
#include "fw_download.h"
#include "zt9612_power.h"
#include "zt9612_tx.h"
#include "zt9612_rx.h"

const struct device_info_ops __zt9612_usb_device_info = {
	.tx_desc_size = ZT9612_TX_DESC_LENGTH + PROTOCOL_BASE_HEADER_SIZE,

	.power_on = zt9612_power_on,
	.power_off = zt9612_power_off,
	.load_firmware = zt9612_common_load_firmware,
	.fill_tx_desc = zt9612_fill_tx_desc,
};

const struct device_info_ops __zt9612_uart_device_info = {
	.tx_desc_size = ZT9612_TX_DESC_LENGTH + PROTOCOL_BASE_HEADER_SIZE,

	.power_on = zt9612_power_on,
	.power_off = zt9612_power_off,
	.load_firmware = zt9612_common_load_firmware,
	.fill_tx_desc = zt9612_fill_tx_desc,
};

