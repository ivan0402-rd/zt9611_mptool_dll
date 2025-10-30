/*
 * zt_os_file.h
 *
 * used for file read and write.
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
#ifndef __ZT_OS_FILE_H__
#define __ZT_OS_FILE_H__

#include <stdint.h>
#include <stdio.h>
typedef FILE zt_file;
typedef uint32_t loff_t;

zt_file *zt_os_file_open(const char *path);
int zt_os_file_read(zt_file *file, loff_t offset, unsigned char *data, unsigned int size);
int zt_os_file_readline(zt_file *file, loff_t *offset, unsigned char *data, unsigned int size);
size_t zt_os_file_size (zt_file *file);
void zt_os_file_close(zt_file *file);

#endif

