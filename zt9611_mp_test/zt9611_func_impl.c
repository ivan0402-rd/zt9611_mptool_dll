#include <stdio.h>
#include <windows.h>
#include "ztop_mp.h"


#define USER_MAX_PARAM_CNT  (32)


#define VID_USB_ZTOP 0x350b

#define PID_USB_9612 0x9612
#define PID_USB_9611 0x9611




struct str_part {
	char* str;
	int   str_len;
};

struct str_struct {
	int params_cnt;         /* indicate the number of params to deal with */
	int cur_para_idx;       /* point to the start param to deal with */
	struct str_part params[USER_MAX_PARAM_CNT];
};



////////////////////////////////////////////////////////////////////

static void* g_handle = NULL;
int cmd_load_bin(char* args[], int num_args)
{
	printf("===DLL VERSION: %s===\n", zt_mp_dll_version());
	DWORD64 startTime = GetTickCount64();

#if 1
	if (num_args == 0)
	{
		printf("ZT9611 Try to open %s\n\n", "zt9611_fw.bin");
		g_handle = zt_mp_usb_open(VID_USB_ZTOP, PID_USB_9611, "zt9611_fw.bin");
	}
	else
	{
		printf("Try to open %s\n\n", args[0]);
		g_handle = zt_mp_usb_open(VID_USB_ZTOP, PID_USB_9611, args[0]);
	}
#else
	printf("ZT9612 Try to open %s\n\n", "zt9612_fw_292.bin");
	g_handle = zt_mp_usb_open(VID_USB_ZTOP, PID_USB_9612, "zt9612_fw_292.bin");
#endif

	DWORD64 endTime = GetTickCount64();
	DWORD64 duration = endTime - startTime;

	printf("===========SPEND %lld ms ==============\n\n", duration);

	Sleep(500);

	if (g_handle == NULL)
	{
		printf("usb open fails ...\n");
		return -1;
	}

	printf("Enter mp mode ...\n");
	//zt_mp_mp_ctrl(g_handle, 1);

	Sleep(100);



}

int cmd_exit(char* args[], int num_args)
{
	if (g_handle)
	{
		printf("Exit mp mode ...\n");
		//zt_mp_mp_ctrl(g_handle, 0);
		Sleep(100);
		zt_mp_usb_close(g_handle);
		g_handle = NULL;
	}

	return 0;
}


struct he_rate {
	uint8_t mcs;
	uint8_t bw;
	uint8_t nss;
	uint8_t gi;
	uint8_t ltf;
	uint8_t dcm;
};


int cmd_wifi_tx_test(char* args[], int num_args)
{

	int chan_idx = 13;	//0~12 mean channel 1~13
					//13   mean channel 14
					//14~33   mean channel 36~144,(5180~5720)
					//34~38   mean channel 149~165 (5745~5825)
					//22  mean channel 100

	int bw_idx = 0;		//0: 20MHZ
						//1: 40M-
						//2: 40M+
						//5: 80M-
						//6: 80M+

	uint8_t nAntenna = 0;
	uint8_t rate_type = 0;	//0: g 54M
							//1: n MCS7
							//2: ac MCS7
							//3: ax MCS7
	
	int ret;


	if (g_handle == NULL)
	{
		return -1;
	}

	if (num_args == 2)
	{
		char* endptr;
		chan_idx = strtol(args[0], &endptr, 10);
		rate_type = strtol(args[1], &endptr, 10);
	}
	else
	{
		printf("format err, use defult setting ... \n");
	}

	printf("chan_idx = %d, rate_type = %d\n", chan_idx, rate_type);


	for (int j = 0; j < 10; j++)
	{

	//砞竚獺笵把计
	printf("channel\n");
	zt_mp_80211_channel_set(g_handle, chan_idx, bw_idx);
	Sleep(500);

	//砞竚硉瞯家Α
	printf("rate\n");
	if (rate_type == 0)
	{
		printf("G 54M\n");
		zt_mp_leagcy_rate(g_handle, 11, bw_idx, 1);	//11 54M
	}
	else if (rate_type == 1)
	{
		printf("N mcs7\n");
		zt_mp_ht_rate(g_handle, 7, bw_idx, 0);
	}
	else if (rate_type == 2)
	{
		printf("AC mcs7\n");
		zt_mp_vht_rate(g_handle, 7, bw_idx, 0, 0);
	}
	else if (rate_type == 3)
	{
		printf("AX mcs7\n");
		//ZT_DLL_EXPORT int zt_mp_he_rate(void* handle, uint8_t he_mode, struct he_rate* he_rate)
		struct he_rate tx_he_rate;
		tx_he_rate.mcs = 7;
		tx_he_rate.bw = bw_idx;
		tx_he_rate.nss = 0;
		tx_he_rate.gi = 0;
		tx_he_rate.ltf = 0;
		tx_he_rate.dcm = 0;

		zt_mp_he_rate(g_handle, 5, &tx_he_rate);
	}

	Sleep(500);

	//玡岿
	printf("fec\n");
	if (rate_type <= 0)	//bga
	{
		zt_mp_fec_coding(g_handle, 0);
	}
	else
	{
		zt_mp_fec_coding(g_handle, 1);
	}

	Sleep(500);
	//ぱ絬皌竚
	zt_mp_ntx_antanset(g_handle, 0, nAntenna);
	Sleep(500);

	//瞯北
	printf("tpc\n");
	zt_mp_tpc_code(g_handle, 40);	//default 40
	Sleep(500);

	//盽砏TX

		printf("TX START... count %d\n", j);

		struct str_struct params = { 0 };
		const char* tx_start_cmd_parts[] = { "tx", "on", "0", "1", "1400", "0", "0", "2" };
		const char* tx_stop_cmd_parts[] = { "tx", "off", "0", "1", "1400" };
		int num_parts = sizeof(tx_start_cmd_parts) / sizeof(tx_start_cmd_parts[0]);

		for (int i = 0; i < num_parts; i++)
		{
			params.params[i].str = (char*)tx_start_cmd_parts[i];
			params.params[i].str_len = strlen(tx_start_cmd_parts[i]);
			params.params_cnt++;
		}

		params.cur_para_idx = 1;
		params.params_cnt = 8;

		ret = zt_mp_trx_test_tx_handle(g_handle, &params, NULL, NULL);


		Sleep(10000);
		printf("TX STOP!!!\n");

		num_parts = sizeof(tx_stop_cmd_parts) / sizeof(tx_stop_cmd_parts[0]);
		for (int i = 0; i < num_parts; i++)
		{
			params.params[i].str = (char*)tx_stop_cmd_parts[i];
			params.params[i].str_len = strlen(tx_stop_cmd_parts[i]);
			params.params_cnt++;
		}

		params.cur_para_idx = 1;
		params.params_cnt = 5;

		ret = zt_mp_trx_test_tx_handle(g_handle, &params, NULL, NULL);

		Sleep(1000);
	}

	return 0;

}

int cmd_wifi_rx_test(char* args[], int num_args)
{

	int nAntenna = 1;
	int chan_idx = 13;
	int bw_idx = 0;

	int ret;
	const char* cmd_parts[] = { "rx", "on","11:22:33:44:55:66" };
	struct str_struct params = { 0 };
	int num_parts = sizeof(cmd_parts) / sizeof(cmd_parts[0]);

	if (g_handle == NULL)
	{
		return -1;
	}

	printf("<<< Set Channel CH 7, 20M >>>\n");
	if( zt_mp_80211_channel_set(g_handle, chan_idx, bw_idx) )
	{
		printf("Set Channel fail\n");
		return -1;
	}

	//Sleep(500);

	for (int i = 0; i < num_parts && i < 10; i++) {
		params.params[i].str = (char*)cmd_parts[i];
		params.params[i].str_len = (int)strlen(cmd_parts[i]);
		params.params_cnt++;
	}
	params.params_cnt = 3;
	params.cur_para_idx = 1; // must set 1, not zero!!!!!

	printf("<<< RX ON >>>\n");
	if (zt_mp_trx_test_rx_handle(g_handle, &params, NULL, NULL))
	{
		printf("RX Start fail\n");
		return -1;
	}


	//Sleep(1000);
	printf("<<< Reset Count >>>\n");
	zt_mp_trx_hard_stat_reset(g_handle);

	for (int i=0;i<1000;i++)
	{
		//zt_mp_trx_hard_stat_reset(g_handle);
		Sleep(1000);

		struct trx_hw_stat rx_hw_stat = { 0 };
		if (zt_mp_trx_hard_stat_get(g_handle, &rx_hw_stat))
		{
			printf("\n\nget count fail!!!!!!!\n\n\n");
			break;
		}

		printf("\n======== %d ========\n", i+1);
		printf("  mac ok count: %u\n", rx_hw_stat.mac_rx_ok_count);
		printf("  mac err count: %u\n", rx_hw_stat.mac_rx_err_count);
		printf("  phy ok count: %u\n", rx_hw_stat.phy_rx_ok_count);
		printf("  phy err count: %u\n", rx_hw_stat.phy_rx_err_count);

		printf("\n");
/*
		uint32_t value = 0;
		ret = zt_wf_hw_read_reg_exp(g_handle, 0x28c60080, &value, 4); //phy ok
		printf("  0x28c60080 = 0x%08X\n", value);
		ret = zt_wf_hw_read_reg_exp(g_handle, 0x28c60084, &value, 4); //phy err
		printf("  0x28c60084 = 0x%08X\n", value);
*/

		//printf("\n\n\n\n");
		//ret = zt_wf_hw_read_reg_exp(g_handle, 0x00000000, &value, 4); //phy err
		//printf("0x00000000 = 0x%08X\n", value);

	}

	const char* rx_stop_cmd_parts[] = { "rx", "off" };
	num_parts = sizeof(rx_stop_cmd_parts) / sizeof(rx_stop_cmd_parts[0]);

	for (int i = 0; i < num_parts && i < 10; i++) {
		params.params[i].str = (char*)rx_stop_cmd_parts[i];
		params.params[i].str_len = (int)strlen(rx_stop_cmd_parts[i]);
		params.params_cnt++;
	}
	params.params_cnt = 2;
	params.cur_para_idx = 1; // must set 1, not zero!!!!!


	printf("<<< RX Off >>>\n");
	if (zt_mp_trx_test_rx_handle(g_handle, &params, NULL, NULL))
	{
		printf("RX STOP fail\n");
		return -1;
	}


	return 0;
}

int cmd_efuse_read(char* args[], int num_args)
{

#if 0
	//ZT_DLL_EXPORT int zt_mp_reg_read(void* handle, uint32_t addr, uint8_t * buffer, uint32_t len);
	uint32_t addr = 0x0;
	uint32_t value = 0;
	int ret;

	//ret = zt_mp_reg_read(g_handle, addr, &value, 4);
	
	//ZT_DLL_EXPORT int zt_wf_hw_read_reg_exp(void* handle, unsigned int addr, void* buf, int read_size)
	//ret = zt_wf_hw_read_reg_exp(g_handle, addr, &value, 4);

	printf("value = 0x%x (%d)\n", value, ret);

#elif 1
	uint8_t buf[10] = { 0 };
	uint8_t efuse_code = 0;
	uint16_t len = 6;
	uint16_t free_size = 0;
	
	int ret;



	ret = zt_mp_efuse_free_physpace_get(g_handle, &free_size);
	printf("efuse free size %d bytes (%d)\n\n", free_size, ret);

	Sleep(10);

/*
	efuse_code = 5;
	len = 2;
	ret = zt_mp_efuse_get(g_handle, efuse_code, buf, len);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xdc, buf, 2);
	printf("XTAL 0x%x, 0x%x (%d)\n\n", buf[0], buf[1], ret);

	Sleep(10);

*/
/*
	efuse_code = 0;
	len = 6;
	ret = zt_mp_efuse_get(g_handle, efuse_code, buf, len);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xd0, buf, 6);
	printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X (%d)\n\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], ret);

	Sleep(10);
*/
	efuse_code = 6;
	len = 1;
	ret = zt_mp_efuse_get(g_handle, efuse_code, buf, len);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xd0, buf, 6);
	printf("Tempcal 0x%02x (%d)\n\n", buf[0], ret);

	Sleep(10);

/*
	efuse_code = 9;
	len = 9;
	ret = zt_mp_efuse_get(g_handle, efuse_code, buf, len);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xd0, buf, 6);
	printf("Powercal 0x%x  0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x(%d)\n\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], buf[8], ret);

	Sleep(10);
*/
/*
	len = 2;
	ret = zt_mp_efuse_logic_read(g_handle, 0x0, buf, len);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xd0, buf, 6);
	printf("CHIP_ID: %02X %02X (%d)\n\n", buf[0], buf[1],  ret);
*/

#else


	int ret = 0;
	int i;
	int efuse_len = 2;
	uint8_t buf[512];

	if (num_args == 1)
	{
		char* endptr;
		efuse_len = strtol(args[0], &endptr, 10);
		if (efuse_len > 512)
		{
			printf("%d out of range, efuse_len set 512\n", efuse_len);
			efuse_len = 512;
		}
	}

	printf("efuse len === %d\n", efuse_len);

	//ret = zt_mp_efuse_logic_read(g_handle, 0x00, buf, efuse_len);
	ret = zt_mp_efuse_physical_read(g_handle, 0x00, buf, efuse_len);

	if (ret < 0)
	{
		printf("efuse read fails!\n");
		return;
	}

	for (i=0;i< efuse_len;i++)
	{

		if (i % 8 == 0)
			printf("\n");

		printf("%02X, ", buf[i]);



	}
	printf("\nreturn %d\n======\n",ret);

#endif

	return 0;
}

int cmd_efuse_write(char* args[], int num_args)
{
	uint8_t buf[10] = { 0 };
	uint8_t efuse_code = 9;
	uint16_t len = 4;
	uint16_t free_size = 0;

	int ret;

/*
	efuse_code = 9;
	len = 9;

	buf[0] = 0x09;
	buf[1] = 0x08;
	buf[2] = 0x07;
	buf[3] = 0x06;
	buf[4] = 0x05;
	buf[5] = 0x04;
	buf[6] = 0x03;
	buf[7] = 0x02;
	buf[8] = 0x01;


	ret = zt_mp_efuse_set(g_handle, efuse_code, buf, len);
	printf("POWERCAL 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%d (%d)\n", buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7], buf[8], ret);

*/

/*
	efuse_code = 5;
	len = 2;

	buf[0] = 0x21;
	buf[1] = 0x22;

	ret = zt_mp_efuse_set(g_handle, efuse_code, buf, len);

	printf("Write XTAL return (%d)\n",  ret);
*/

	efuse_code = 6;
	len = 1;

	buf[0] = 24;

	ret = zt_mp_efuse_set(g_handle, efuse_code, buf, len);

	printf("Write tempcal return (%d)\n", ret);

	return 0;
}


int cmd_func_test(char* args[], int num_args)
{
	/*
	int ret;
	int i;

	uint32_t addr = 0x28c6000c;
	uint32_t value = 0;



	0x28C6_000C	0x1
	0x28C6_0000	0x1
	0x28C6_0000	0x3
	0x28C6_0000	0x103
	0x28C6_0080	READ[31:0]STAT_FRAME_OK: Number of received frames with FCS OK

	value = 0x1;
	zt_wf_hw_write_reg_exp(g_handle, 0x28c6000c, &value, 4);

	value = 0x1;
	zt_wf_hw_write_reg_exp(g_handle, 0x28c60000, &value, 4);

	value = 0x3;
	zt_wf_hw_write_reg_exp(g_handle, 0x28c60000, &value, 4);

	value = 0x103;
	zt_wf_hw_write_reg_exp(g_handle, 0x28c60000, &value, 4);


	for (i = 0; i < 10; i++)
	{
		Sleep(1000);
		ret = zt_wf_hw_read_reg_exp(g_handle, 0x28C60080, &value, 4);
		printf("0x%x\n", value);

		ret = zt_wf_hw_read_reg_exp(g_handle, 0x28C60084, &value, 4);
		printf("0x%x\n", value);

		ret = zt_wf_hw_read_reg_exp(g_handle, 0x28C6008C, &value, 4);
		printf("0x%x\n", value);
	}
	return ret;
	*/


	/*
	uint16_t value;

	if (zt_mp_temperature_get(g_handle, &value))
	{
		printf("Get Temperature fails!\n");
	}

	printf("TEMPERATURE = %d\n", value);
	*/

	/*
	int ret;
	int len = 2;
	uint8_t buf[10] = { 0 };

	buf[0] = 0x11;
	buf[1] = 0x96;


	ret = zt_mp_efuse_logic_write(g_handle, 0x00, buf, 2);
	//ret = zt_mp_efuse_logic_read(g_handle, 0xd0, buf, 6);
	printf("write CHIP_ID: %02X %02X (%d)\n", buf[0], buf[1], ret);
	*/

	return 0;
}






int cmd_regr(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint32_t addr = strtol(args[0], &endptr, 16);
	uint32_t value = 0x00000000;

	int ret = zt_wf_hw_read_reg_exp(g_handle, addr, &value, 4);
	printf("value = 0x%08x\n", value);
	return ret;

}

int cmd_regw(char* args[], int num_args)
{
	if (num_args != 2) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint32_t addr = strtol(args[0], &endptr, 16);
	uint32_t value = strtol(args[1], &endptr, 16);

	printf("addr = 0x%08x, value = 0x%08x\n", addr, value);

	return zt_wf_hw_write_reg_exp(g_handle, addr, &value, 4);

}

int cmd_set_channel(char* args[], int num_args)
{

	int chan_idx = 13;	//0~12 mean channel 1~13
					//13   mean channel 14
					//14~33   mean channel 36~144,(5180~5720)
					//34~38   mean channel 149~165 (5745~5825)
					//22  mean channel 100

	int bw_idx = 0;		//0: 20MHZ
						//1: 40M-
						//2: 40M+
						//5: 80M-
					
	int ret;


	if (g_handle == NULL)
	{
		return -1;
	}

	if (num_args == 1)
	{
		char* endptr;
		chan_idx = strtol(args[0], &endptr, 10);
	}

	printf("chan_idx = %d, Set Channel %d\n", chan_idx, chan_idx+1);
	if (zt_mp_80211_channel_set(g_handle, chan_idx, bw_idx))
	{
		printf("Set Channel fail\n");
		return -1;
	}


	return 0;
}


/// BT 

int cmd_bt_test_mode_enable(char* args[], int num_args)
{
	int ret = zt_mp_btcore_test_mode_enable(g_handle);
	if (ret == 0)
		printf("bt enable success!!!\n");
	else
		printf("bt enable faile!!!\n");


	return ret;
}

int cmd_bt_set_hci_reset(char* args[], int num_args)
{
	int ret = zt_mp_btcore_set_hci_reset(g_handle);
	if (ret == 0)
		printf("BT RESET SUCCESS!\n");
	else
		printf("BT RESET Fails!\n");


	return ret;
}


int cmd_ble_tx(char* args[], int num_args)
{
	int ret = zt_mp_btcore_ble_tx(g_handle);
	if (ret == 0)
		printf("BLE TX SUCCESS!\n");
	else
		printf("BLE TX Fails!\n");

}

int cmd_ble_rx(char* args[], int num_args)
{
	int ret = zt_mp_btcore_ble_rx(g_handle);
	if (ret == 0)
		printf("BLE RX SUCCESS!\n");
	else
		printf("BLE RX Fails!\n");

}

int cmd_ble_stop(char* args[], int num_args)
{
	uint32_t rx_count;

	int ret = zt_mp_btcore_ble_stop(g_handle, &rx_count);
	if (ret == 0)
	{
		printf("ble rx total count === %d\n", rx_count);
		printf("BLE STOP SUCCESS!\n");
	}
	else
		printf("BLE STOP Fails!\n");

}

int cmd_bt_tx_start(char* args[], int num_args)
{
	int ret = zt_mp_btcore_bt_tx_start(g_handle);
	if (ret == 0)
		printf("BT TX START SUCCESS!\n");
	else
		printf("BT TX START Fails!\n");
}
int cmd_bt_tx_stop(char* args[], int num_args)
{
	int ret = zt_mp_btcore_bt_tx_stop(g_handle);
	if (ret == 0)
		printf("BT TX STOP SUCCESS!\n");
	else
		printf("BT TX STOP Fails!\n");
}
int cmd_bt_rx_start(char* args[], int num_args)
{
	int ret = zt_mp_btcore_bt_rx_start(g_handle);
	if (ret == 0)
		printf("BT RX START SUCCESS!\n");
	else
		printf("BT RX START Fails!\n");

}
int cmd_bt_rx_stop(char* args[], int num_args)
{
	uint32_t rx_count;

	int ret = zt_mp_btcore_bt_rx_stop(g_handle, &rx_count);
	if (ret == 0)
	{
		printf("bt rx total count === %d\n", rx_count);
		printf("BT RX STOP SUCCESS!\n");
	}
	else
		printf("BT RX STOP Fails!\n");

}

//PARAM
int cmd_bt_set_channel(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint8_t ch = strtol(args[0], &endptr, 10);

	printf("channel = %d\n", ch);

	int ret = zt_mp_btcore_set_channel(g_handle, ch);
	if (ret == 0)
		printf("BT SET Channel SUCCESS!\n");
	else
		printf("BT SET Channel Fails!\n");

}
int cmd_bt_set_packet_type(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint8_t type = strtol(args[0], &endptr, 10);

	printf("packet_type = %d\n", type);

	int ret = zt_mp_btcore_set_packet_type(g_handle, type);
	if (ret == 0)
		printf("BT SET TYPE SUCCESS!\n");
	else
		printf("BT SET TYPE Fails!\n");

}
int cmd_bt_set_payload_type(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint8_t type = strtol(args[0], &endptr, 10);

	printf("payload_type = %d\n", type);

	int ret = zt_mp_btcore_set_payload_type(g_handle, type);
	if (ret == 0)
		printf("BT SET PYALOAD SUCCESS!\n");
	else
		printf("BT SET PYALOAD Fails!\n");

}
int cmd_bt_set_tx_packet_count(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint16_t count = strtol(args[0], &endptr, 10);

	printf("tx_packet_count = %d\n", count);

	int ret = zt_mp_btcore_set_tx_packet_count(g_handle, count);
	if (ret == 0)
		printf("BT SET PACKET COUNT SUCCESS!\n");
	else
		printf("BT SET PACKET COUNT Fails!\n");

}
int cmd_bt_set_whiten_coeff(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint8_t coeff = strtol(args[0], &endptr, 16);

	printf("whiten coeff = 0x%x\n", coeff);

	int ret = zt_mp_btcore_set_whiten_coeff(g_handle, coeff);
	if (ret == 0)
		printf("BT SET COEFF SUCCESS!\n");
	else
		printf("BT SET COEFF Fails!\n");

}
int cmd_bt_set_tx_gain_index(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	int8_t index = strtol(args[0], &endptr, 10);

	printf("tx_gain_index = %d\n", index);

	int ret = zt_mp_btcore_set_tx_gain_index(g_handle, index);
	if (ret == 0)
		printf("BT SET GAIN INDEX SUCCESS!\n");
	else
		printf("BT SET GAIN INDEX Fails!\n");

}
int cmd_bt_set_address(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint64_t addr = strtoull(args[0], &endptr, 16);

	printf("bt_address = 0x%llx\n", addr);

	int ret = zt_mp_btcore_set_address(g_handle, addr);
	if (ret == 0)
		printf("BT SET HIT ADDRESS SUCCESS!\n");
	else
		printf("BT SET HIT ADDRESS Fails!\n");

}
int cmd_bt_set_rate(char* args[], int num_args)
{
	if (num_args != 1) {
		printf("format fails\n");
		return -1;
	}

	char* endptr;
	uint8_t rate = strtol(args[0], &endptr, 10);

	printf("rate = %d\n", rate);

	int ret = zt_mp_btcore_set_rate(g_handle, rate);
	if (ret == 0)
		printf("BT SET RATE SUCCESS!\n");
	else
		printf("BT SET RATE Fails!\n");

}

int cmd_write_chip_id(char* args[], int num_args)
{
	int ret;
	int len = 2;
	uint8_t buf[10] = { 0 };

	buf[0] = 0x11;
	buf[1] = 0x96;


	ret = zt_mp_efuse_logic_write(g_handle, 0x00, buf, 2);
	printf("write CHIP_ID: %02X %02X (%d)\n", buf[0], buf[1], ret);
	return 0;

}
