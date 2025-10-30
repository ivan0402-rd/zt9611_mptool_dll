/*
 * zt_os_file.c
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
#include "zt_os_file.h"
#include "zt_log.h"

zt_file *zt_os_file_open (const char *path)
{
   return fopen(path, "rb");
}

int zt_os_file_read (zt_file *file, loff_t offset,
                         unsigned char *data, unsigned int size)
{
  int length;
  fseek(file, offset, SEEK_SET);
  length = fread(data,1, size, file);
  if(length != size) {
    ztop_log_info("[%s]: read file length error", __func__);
  }
  return length;
}

// int zt_os_file_readline (zt_file *file, loff_t *offset,
//                          unsigned char *data, unsigned int size)
// {
//  int ret;
//  int num_read;
//  unsigned char *eol;
//  
//  fseek(file, *offset, SEEK_SET);
//  num_read =  fread(data,1, size, file);
//  if(num_read <= 0) {
//    return 0;
//  }
//  eol = (unsigned char *)strstr((char const *)data, "\r\n");
//  if (eol != NULL) {
//    *eol++ = '\0';
//    *eol++ = '\0';
//    ret = (size_t)(eol - data);
//    *offset = ftell(file) - (num_read - ret);
//  } else {
//    return -1;
//  }
//  
//  return ret;
// }

size_t zt_os_file_size (zt_file *file)
{
    return fseek(file, 0L, SEEK_END);
}


void zt_os_file_close (zt_file *file)
{
    fclose(file);
}

