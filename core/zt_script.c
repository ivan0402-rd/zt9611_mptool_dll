#include <stdint.h>
#include <stdbool.h>
#include <windows.h>

#include "zt_script.h"
#include "zt_core_dbg.h"
#include "zt9612_rx.h"
#include "zt_os_mem.h"


struct efuse_code_mapping {
	char* name;
	uint8_t logic_addr;
	uint8_t logic_len;
};

static struct efuse_code_mapping zt9611_efuse_map[] = {
	{ "mac"			, 0xd0, 6},	//MAC
	{ "vid"			, 0x00, 0},
	{ "pid"			, 0x00, 0},
	{ "manu"		, 0x00, 0},
	{ "prod"		, 0x00, 0},
	{ "freqcal"		, 0xe1, 2},	//xtal
	{ "tempcal"		, 0xe6, 1},	//temperature cal
	{ "thermal"		, 0x00, 0},
	{ "channelplan"	, 0x00, 0},
	{ "powercal"	, 0xd8, 9},	//power cal
	{ "vcm"			, 0x00, 0},
	{ "bt_mac"		, 0x00, 0},
};


static uint32_t mapping_lpf_addr[] =
{
	//WF0
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	//WF1
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
	0x2400C428,
};
static uint32_t mapping_lpf_value[] =
{
	0x13,	//+6dB
	0x12,	//+4dB
	0x11,	//+2dB
	0x10,	//+0dB
	0x15,	//-2dB
	0x16,	//-4dB
	0x17,	//-6dB
	0x14	//-8dB
};

static uint32_t get_lpf_addr_idx(uint8_t rate_idx)
{
	return mapping_lpf_addr[rate_idx];
}
static uint32_t get_lpf_value_by_idx(uint8_t power_idx)
{
	return mapping_lpf_value[power_idx];
}

int regw(struct hif_node_st* hif_node, uint32_t addr, uint32_t value)
{
	uint8_t* buffer = &value;
	return zt_wf_hw_write_reg_exp(hif_node, addr, buffer, 4);
}
int regr(struct hif_node_st* hif_node, uint32_t addr, uint32_t* value)
{
	uint8_t* buffer = (uint8_t*)value;
	return zt_wf_hw_read_reg_exp(hif_node, addr, buffer, 4);
}

// native function
int native_mp_set_power_code(void* handle, uint8_t wf0_2g_power, uint8_t wf0_5g_power, uint8_t wf1_2g_power, uint8_t wf1_5g_power)
{
	uint32_t value;

	if (wf0_2g_power)
	{
		regr(handle, 0x2400C120, &value);

		value = value & 0xFFFFFFE0;
		value = value | (wf0_2g_power&0xF) | 0x10;

		regw(handle, 0x2400C120, value);
	}

	if (wf0_5g_power)
	{
		regr(handle, 0x2400C120, &value);

		value = value & 0xFFFFE0FF;
		value = value | ( (wf0_5g_power & 0xF )<<8) | 0x1000;

		regw(handle, 0x2400C120, value);
	}

	if (wf1_2g_power)
	{
		;
	}

	if (wf1_5g_power)
	{
		;
	}
	return 0;
}
int native_mp_get_power_code(void* handle, uint8_t* wf0_2g_power, uint8_t* wf0_5g_power, uint8_t* wf1_2g_power, uint8_t* wf1_5g_power)
{
	uint32_t value;

	if (wf0_2g_power)
	{
		regr(handle, 0x2400C120, &value);

		value = value & 0xF;
		*wf0_2g_power = value;
	}

	if (wf0_5g_power)
	{
		regr(handle, 0x2400C120, &value);

		value = value & 0x0F00;
		value = value >> 8;
		*wf0_5g_power = value;
	}

	return 0;
}
int native_mp_set_lpf_code(void* handle, uint8_t rate_idx, uint8_t power_idx)
{
	uint32_t lpf_addr = 0x0;
	uint32_t lpf_value = 0x0;

	if (rate_idx > 47)
		return -1;
	if (power_idx > 9)
		return -1;

	lpf_addr = get_lpf_addr_idx(rate_idx);
	lpf_value = get_lpf_value_by_idx(power_idx);

	regw(handle, lpf_addr, lpf_value);

	return 0;
}
int native_mp_get_lpf_code(void* handle, uint8_t rate_idx, uint8_t* power_idx)
{

	uint32_t lpf_addr = 0x0;
	uint32_t lpf_value = 0x0;
	int i;
	*power_idx = 255;

	if (rate_idx > 47)
		return -1;

	lpf_addr = get_lpf_addr_idx(rate_idx);

	regr(handle, lpf_addr, &lpf_value);

	for (i = 0; i < (sizeof(mapping_lpf_value) / sizeof(uint32_t)); i++)
	{
		if (mapping_lpf_value[i] == lpf_value)
		{
			*power_idx = i;
			break;
		}
	}

	if (*power_idx == 255)
	{
		*power_idx = 0;
		return -1;
	}
	else
		return 0;

}

int native_mp_blue_tx_start(void* handle, uint16_t mode, uint16_t idx)
{
	return -1;
}
int native_mp_blue_tx_stop(void* handle, uint16_t mode)
{
	return -1;
}

int native_9611_efuse_get(struct hif_node_st* hif_node, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
	int ret = 0;

	if (sub_cmd > 11)
		return -1;
	if (zt9611_efuse_map[sub_cmd].logic_len == 0)
		return -2;
	if (zt9611_efuse_map[sub_cmd].logic_len != len)
		return -3;

	ret = zt_dbg_efuse_logic_read(hif_node, zt9611_efuse_map[sub_cmd].logic_addr, buffer, len);

	return ret;
}
int native_9611_efuse_set(struct hif_node_st* hif_node, uint8_t sub_cmd, uint8_t* buffer, uint16_t len)
{
	int ret = 0;

	if (sub_cmd > 11)
		return -1;
	if (zt9611_efuse_map[sub_cmd].logic_len == 0)
		return -2;
	if (zt9611_efuse_map[sub_cmd].logic_len != len)
		return -3;

	if (sub_cmd == 5)		//FREQ
	{
		uint8_t temp_buf[4] = { 0 };
		ret = zt_mp_efuse_logic_read(hif_node, 0xe0, &temp_buf[0], 1);
		printf("0xE0 value = 0x%x, ret = %d\n", temp_buf[0], ret);
		ret = zt_mp_efuse_logic_read(hif_node, 0xe3, &temp_buf[3], 1);
		printf("0xE3 value = 0x%x, ret = %d\n", temp_buf[3], ret);
		
		memcpy(temp_buf + 1, buffer, 2);

		ret = zt_mp_efuse_logic_write(hif_node, 0xe0, temp_buf, 4);
		
	}
	else if (sub_cmd == 6)	//TempCal
	{
		uint8_t temp_buf[2] = { 0 };
		ret = zt_mp_efuse_logic_read(hif_node, 0xe7, &temp_buf[1], 1);

		memcpy(temp_buf, buffer, 1);

		ret = zt_mp_efuse_logic_write(hif_node, 0xe6, temp_buf, 2);
	}
	else if(sub_cmd == 9)	//PowerCal
	{
		uint8_t temp_buf[10] = { 0 };
		ret = zt_mp_efuse_logic_read(hif_node, 0xe1, &temp_buf[9], 1);

		memcpy(temp_buf , buffer, 9);

		ret = zt_mp_efuse_logic_write(hif_node, 0xd8, temp_buf, 10);
	}
	else
	{
		ret = zt_mp_efuse_logic_write(hif_node, zt9611_efuse_map[sub_cmd].logic_addr, buffer, len);
	}
	return ret;
}


#define ZT_DLL_EXPORT  __declspec(dllexport)
ZT_DLL_EXPORT int zt_mp_power_code(void* handle, uint8_t wf0_2g_power, uint8_t wf0_5g_power, uint8_t wf1_2g_power, uint8_t wf1_5g_power)
{
	return native_mp_set_power_code(handle, wf0_2g_power, wf0_5g_power, wf1_2g_power, wf1_5g_power);
}
ZT_DLL_EXPORT int zt_mp_get_power_code(void* handle, uint8_t* wf0_2g_power, uint8_t* wf0_5g_power, uint8_t* wf1_2g_power, uint8_t* wf1_5g_power)
{
	return native_mp_get_power_code(handle, wf0_2g_power, wf0_5g_power, wf1_2g_power, wf1_5g_power);
}
ZT_DLL_EXPORT int zt_mp_blue_tx_start(void* handle, uint16_t mode, uint16_t ch_idx)
{
	return native_mp_blue_tx_start(handle, mode, ch_idx);
}
ZT_DLL_EXPORT int zt_mp_blue_tx_stop(void* handle, uint16_t mode)
{
	return native_mp_blue_tx_stop(handle, mode);
}

ZT_DLL_EXPORT int zt_mp_set_lpf_code(void* handle, uint8_t rate_idx, uint8_t power_idx)
{
	return native_mp_set_lpf_code(handle, rate_idx, power_idx);
}

ZT_DLL_EXPORT int zt_mp_get_lpf_code(void* handle, uint8_t rate_idx, uint8_t* power_idx)
{
	return native_mp_get_lpf_code(handle, rate_idx, power_idx);
}