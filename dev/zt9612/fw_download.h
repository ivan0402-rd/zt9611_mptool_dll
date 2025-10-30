/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * firmware download
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT9612_FW_DOWNLOAD_H__
#define __ZT9612_FW_DOWNLOAD_H__

int zt9611_load_firmware(struct hif_node_st *hif_node);
extern int zt9612_common_load_firmware(struct hif_node_st *hif_node);
extern int zt9612_pci_load_firmware(struct hif_node_st *hif_node);

#endif  /* __ZT9612_FW_DOWNLOAD_H__ */
