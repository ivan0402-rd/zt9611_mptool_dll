/*
 * zt_os_mem.h
 *
 * used for memory alloc and free.
 *
 * Author: renhaibo
 *
 * Copyright (c) 2021 Shandong ZTop Microelectronics Co., Ltd
 *
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General  Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 *
 */
#ifndef __ZT_OS_MEM_H__
#define __ZT_OS_MEM_H__

#include <stdint.h>

#define zt_kzalloc(sz)             calloc(1, sz)
#define zt_kmalloc(sz)             malloc(sz)
#define zt_kfree                   free

#define zt_packed                 __attribute__((__packed__))

#define ARRAY_SIZE(a)             (sizeof(a) / sizeof(a[0]))

#define le16_to_cpu(x)      (x)
#define cpu_to_le16(x)      (x)
#define le32_to_cpu(x)      (x)
#define le64_to_cpu(x)      (x)
#define cpu_to_le16(x)      (x)
#define cpu_to_le32(x)      (x)
#define cpu_to_le64(x)      (x)
#define msg_to_cpu_u16(x) le16_to_cpu(x)
#define msg_to_cpu_u32(x) le32_to_cpu(x)

#endif

