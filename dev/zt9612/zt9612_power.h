/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * zt9612 power control
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 */

#ifndef __ZT9612_POWER_H__
#define __ZT9612_POWER_H__

int zt9612_power_off(struct hif_node_st *hif_node);
int zt9612_power_on(struct hif_node_st *hif_node);

#endif  /* __ZT9612_POWER_H__ */



