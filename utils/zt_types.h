/* SPDX-License-Identifier: GPL-2.0-or-later */
/**
 *
 *
 * Util
 *
 * Copyright (C) 2023-2024
 *
 */

#ifndef __TYPES_H__
#define __TYPES_H__

#ifndef uint8_t
typedef unsigned char uint8_t;
#endif

#ifndef uint16_t
typedef unsigned short uint16_t;
#endif

#ifndef uint32_t
typedef unsigned int uint32_t;
#endif

#define ZT_UNUSED(x)        ((void)(x))

#define ZT_ALIGN(x, a)           (((x) + (a) - 1) & ~((a) - 1))

#define ZT_RND2(x)				 ZT_ALIGN(x,2)
#define ZT_RND4(x)				 ZT_ALIGN(x,4)
#define ZT_RND8(x)         		 ZT_ALIGN(x,8)
#define ZT_RND512(x)             ZT_ALIGN(x,512)

#define ZT_MIN(x, y)	        ((x) < (y) ? x : y)
#define ZT_MAX(x, y)	        ((x) > (y) ? x : y)

#define ZT_BIT(x)	            (1 << (x))

#define LEN_0_BYTE                  0
#define LEN_1_BYTE                  1
#define LEN_2_BYTE                  2
#define LEN_3_BYTE                  3
#define LEN_4_BYTE                  4
#define LEN_5_BYTE                  5
#define LEN_6_BYTE                  6
#define LEN_7_BYTE                  7
#define LEN_8_BYTE                  8
#define LEN_9_BYTE                  9
#define LEN_10_BYTE                 10
#define LEN_11_BYTE                 11
#define LEN_12_BYTE                 12
#define LEN_13_BYTE                 13
#define LEN_14_BYTE                 14
#define LEN_15_BYTE                 15
#define LEN_16_BYTE                 16
#define LEN_17_BYTE                 17
#define LEN_18_BYTE                 18
#define LEN_19_BYTE                 19
#define LEN_20_BYTE                 20
#define LEN_21_BYTE                 21
#define LEN_22_BYTE                 22
#define LEN_23_BYTE                 23
#define LEN_24_BYTE                 24
#define LEN_25_BYTE                 25
#define LEN_26_BYTE                 26
#define LEN_27_BYTE	                27
#define LEN_28_BYTE                 28
#define LEN_29_BYTE                 29
#define LEN_30_BYTE                 30
#define LEN_31_BYTE                 31
#define LEN_32_BYTE	                32
#define LEN_128_BYTE	            128

#define LEN_250_BYTE                250
#define LEN_512_BYTE                512
#define LEN_2048_BYTE               2048

#define BIT_0_MASK                  0x1
#define BIT_1_MASK                  0x2
#define BIT_2_MASK                  0x4
#define BIT_3_MASK                  0x8
#define BIT_4_MASK                  0x10
#define BIT_5_MASK                  0x20
#define BIT_6_MASK                  0x40
#define BIT_7_MASK                  0x80
#define BIT_8_MASK                  0x100
#define BIT_9_MASK                  0x200
#define BIT_10_MASK                 0x400
#define BIT_11_MASK                 0x800
#define BIT_12_MASK                 0x1000
#define BIT_13_MASK                 0x2000
#define BIT_14_MASK                 0x4000
#define BIT_15_MASK                 0x8000

/********************************************************************************
** Macros to get and put bytes to and from a stream (Little Endian format).
*/
#define uint32_t_to_stream(p, u32) {*(p)++ = (uint8_t)(u32); *(p)++ = (uint8_t)((u32) >> 8); *(p)++ = (uint8_t)((u32) >> 16); *(p)++ = (uint8_t)((u32) >> 24);}
#define uint24_to_stream(p, u24) {*(p)++ = (uint8_t)(u24); *(p)++ = (uint8_t)((u24) >> 8); *(p)++ = (uint8_t)((u24) >> 16);}
#define uint16_t_to_stream(p, u16) {*(p)++ = (uint8_t)(u16); *(p)++ = (uint8_t)((u16) >> 8);}
#define uint8_t_to_stream(p, u8)   {*(p)++ = (uint8_t)(u8);}
#define int8_t_to_stream(p, u8)    {*(p)++ = (int8_t)(u8);}
#define array32_to_stream(p, a)  {register int ijk; for (ijk = 0; ijk < 32;           ijk++) *(p)++ = (uint8_t) a[31 - ijk];}
#define array16_to_stream(p, a)  {register int ijk; for (ijk = 0; ijk < 16;           ijk++) *(p)++ = (uint8_t) a[15 - ijk];}
#define array8_to_stream(p, a)   {register int ijk; for (ijk = 0; ijk < 8;            ijk++) *(p)++ = (uint8_t) a[7 - ijk];}
#define bdaddr_to_stream(p, a)   {register int ijk; for (ijk = 0; ijk < BD_ADDR_LEN;  ijk++) *(p)++ = (uint8_t) a[BD_ADDR_LEN - 1 - ijk];}
#define lap_to_stream(p, a)      {register int ijk; for (ijk = 0; ijk < LAP_LEN;      ijk++) *(p)++ = (uint8_t) a[LAP_LEN - 1 - ijk];}
#define devclass_to_stream(p, a) {register int ijk; for (ijk = 0; ijk < DEV_CLASS_LEN;ijk++) *(p)++ = (uint8_t) a[DEV_CLASS_LEN - 1 - ijk];}
#define array_to_stream(p, a, len) {register int ijk; for (ijk = 0; ijk < len;        ijk++) *(p)++ = (uint8_t) a[ijk];}
#define reverse_array_to_stream(p, a, len)  {register int ijk; for (ijk = 0; ijk < len; ijk++) *(p)++ = (uint8_t) a[len - 1 - ijk];}

#define stream_to_uint8_t(u8, p)   {u8 = (uint8_t)(*(p)); (p) += 1;}
#define stream_to_uint16_t(u16, p) {u16 = ((uint16_t)(*(p)) + (((uint16_t)(*((p) + 1))) << 8)); (p) += 2;}
#define stream_to_uint24(u32, p) {u32 = (((uint32_t)(*(p))) + ((((uint32_t)(*((p) + 1)))) << 8) + ((((uint32_t)(*((p) + 2)))) << 16) ); (p) += 3;}
#define stream_to_uint32_t(u32, p) {u32 = (((uint32_t)(*(p))) + ((((uint32_t)(*((p) + 1)))) << 8) + ((((uint32_t)(*((p) + 2)))) << 16) + ((((uint32_t)(*((p) + 3)))) << 24)); (p) += 4;}
#define stream_to_bdaddr(a, p)   {register int ijk; register uint8_t *pbda = (uint8_t *)a + BD_ADDR_LEN - 1; for (ijk = 0; ijk < BD_ADDR_LEN; ijk++) *pbda-- = *p++;}
#define stream_to_array32(a, p)  {register int ijk; register uint8_t *_pa = (uint8_t *)a + 31; for (ijk = 0; ijk < 32; ijk++) *_pa-- = *p++;}
#define stream_to_array16(a, p)  {register int ijk; register uint8_t *_pa = (uint8_t *)a + 15; for (ijk = 0; ijk < 16; ijk++) *_pa-- = *p++;}
#define stream_to_array8(a, p)   {register int ijk; register uint8_t *_pa = (uint8_t *)a + 7; for (ijk = 0; ijk < 8; ijk++) *_pa-- = *p++;}
#define stream_to_devclass(a, p) {register int ijk; register uint8_t *_pa = (uint8_t *)a + DEV_CLASS_LEN - 1; for (ijk = 0; ijk < DEV_CLASS_LEN; ijk++) *_pa-- = *p++;}
#define stream_to_lap(a, p)      {register int ijk; register uint8_t *plap = (uint8_t *)a + LAP_LEN - 1; for (ijk = 0; ijk < LAP_LEN; ijk++) *plap-- = *p++;}
#define stream_to_array(a, p, len) {register int ijk; for (ijk = 0; ijk < len; ijk++) ((uint8_t *) a)[ijk] = *p++;}
#define reverse_stream_to_array(a, p, len) {register int ijk; register uint8_t *_pa = (uint8_t *)a + len - 1; for (ijk = 0; ijk < len; ijk++) *_pa-- = *p++;}

#endif /* end for __TYPES_H__ */

