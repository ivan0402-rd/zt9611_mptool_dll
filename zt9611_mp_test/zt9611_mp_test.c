#include <stdio.h>
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#include "ztop_mp.h"

#define USER_MAX_PARAM_CNT  (32)

struct str_part {
	char* str;
	int   str_len;
};

struct str_struct {
	int params_cnt;         /* indicate the number of params to deal with */
	int cur_para_idx;       /* point to the start param to deal with */
	struct str_part params[USER_MAX_PARAM_CNT];

};


#define MAX_INPUT_LENGTH 256
#define MAX_ARGS 10

void process_command(char* input_line);

int main() {
	char input_line[MAX_INPUT_LENGTH]; // 用於儲存使用者輸入的緩衝區

	printf("歡迎使用自訂 Shell (C 語言版)！\n");
	printf("輸入 'help' 查看可用指令。輸入 'exit' 離開。\n");

	// 無限迴圈，持續接收指令
	while (1) { // 1 表示真，無限迴圈
		printf("MyCShell> "); // 提示使用者輸入

		// 讀取使用者輸入，包括換行符號
		// fgets(buffer, size, stream)
		// input_line: 儲存輸入的緩衝區
		// MAX_INPUT_LENGTH: 緩衝區最大大小
		// stdin: 標準輸入流
		if (fgets(input_line, MAX_INPUT_LENGTH, stdin) == NULL) {
			// 讀取失敗，可能是 EOF 或錯誤
			printf("讀取輸入失敗或已結束。\n");
			break; // 退出迴圈
		}

		// 移除輸入字串末尾的換行符 (如果存在)
		// strcspn: 返回第一個匹配字元集的字元索引
		// 例如： "hello\n" -> '\n' 在索引 5，則會把 input_line[5] 設為 '\0'
		input_line[strcspn(input_line, "\n")] = '\0';

		// 如果使用者輸入的是空字串，則繼續迴圈
		if (strlen(input_line) == 0) {
			continue;
		}

		process_command(input_line); // 處理指令
		printf("\n"); // 每次指令執行後換行，增加可讀性
	}

	return 0; // 程式成功退出
}


// 處理單一指令及參數
void process_command(char* input_line) {
	char* command;
	char* args[MAX_ARGS]; // 用於儲存參數的字串指標陣列
	int num_args = 0;

	// 使用 strtok_s (或 strtok，但 strtok_s 更安全) 切割指令和參數
	// 第一次呼叫 strtok_s 取得指令名稱
	char* context = NULL; // 用於 strtok_s 的上下文指標
	command = strtok_s(input_line, " ", &context);

	if (command == NULL) {
		return; // 空指令，不處理
	}

	// 將指令轉換為小寫以便比對 (選用，但良好習慣)
	// 注意：這裡直接修改了原始的 command 指標，如果需要保留原始大小寫，應複製一份
	for (int i = 0; command[i]; i++) {
		command[i] = tolower(command[i]); // 需要 #include <ctype.h>
	}

	// 取得所有參數
	char* token;
	while ((token = strtok_s(NULL, " ", &context)) != NULL && num_args < MAX_ARGS) {
		args[num_args++] = token;
	}

	// 根據指令執行對應的功能
	if (strcmp(command, "help") == 0) {
		//show_help();
	}
	else if (strcmp(command, "load") == 0) {
		cmd_load_bin(args, num_args);
	}
	else if (strcmp(command, "exit") == 0) {
		printf("等待資源釋放...\n");
		cmd_exit(args, num_args);
		printf("感謝使用，再見！\n");
		exit(0); // 退出程式
	}
	else if (strcmp(command, "tx_test") == 0) {
		cmd_wifi_tx_test(args, num_args);
	}
	else if (strcmp(command, "rx_test") == 0) {
		cmd_wifi_rx_test(args, num_args);
	}
	else if (strcmp(command, "efuse_read") == 0) {
		cmd_efuse_read(args, num_args);
	}
	else if (strcmp(command, "efuse_write") == 0) {
		cmd_efuse_write(args, num_args);
	}
	else if (strcmp(command, "func_test") == 0) {
		cmd_func_test(args, num_args);
	}
	else if (strcmp(command, "regr") == 0)
	{
		cmd_regr(args, num_args);
	}
	else if (strcmp(command, "regw") == 0)
	{
		cmd_regw(args, num_args);
	}
	else if (strcmp(command, "channel") == 0)
	{
		cmd_set_channel(args, num_args);
	}
	/// BT
	else if (strcmp(command, "bt_enable") == 0)
	{
		cmd_bt_test_mode_enable(args, num_args);
	}
	else if (strcmp(command, "bt_reset") == 0)
	{
		cmd_bt_set_hci_reset(args, num_args);
	}
	else if (strcmp(command, "ble_tx") == 0)
	{
		cmd_ble_tx(args, num_args);
	}
	else if (strcmp(command, "ble_rx") == 0)
	{
		cmd_ble_rx(args, num_args);
	}
	else if (strcmp(command, "ble_stop") == 0)
	{
		cmd_ble_stop(args, num_args);
	}

	else if (strcmp(command, "bt_tx_start") == 0)
	{
		cmd_bt_tx_start(args, num_args);
	}
	else if (strcmp(command, "bt_tx_stop") == 0)
	{
		cmd_bt_tx_stop(args, num_args);
	}
	else if (strcmp(command, "bt_rx_start") == 0)
	{
		cmd_bt_rx_start(args, num_args);
	}
	else if (strcmp(command, "bt_rx_stop") == 0)
	{
		cmd_bt_rx_stop(args, num_args);
	}
	//PARAM
	else if (strcmp(command, "bt_set_channel") == 0)
	{
		cmd_bt_set_channel(args, num_args);
	}
	else if (strcmp(command, "bt_set_packet_type") == 0)
	{
		cmd_bt_set_packet_type(args, num_args);
	}
	else if (strcmp(command, "bt_set_payload_type") == 0)
	{
		cmd_bt_set_payload_type(args, num_args);
	}
	else if (strcmp(command, "bt_set_tx_packet_count") == 0)
	{
		cmd_bt_set_tx_packet_count(args, num_args);
	}
	else if (strcmp(command, "bt_set_coeff") == 0)
	{
		cmd_bt_set_whiten_coeff(args, num_args);
	}
	else if (strcmp(command, "bt_set_tx_gain_index") == 0)
	{
		cmd_bt_set_tx_gain_index(args, num_args);
	}
	else if (strcmp(command, "bt_set_address") == 0)
	{
		cmd_bt_set_address(args, num_args);
	}
	else if (strcmp(command, "bt_set_rate") == 0)
	{
		cmd_bt_set_rate(args, num_args);
	}
	else if (strcmp(command, "chip_id") == 0)
	{
		cmd_write_chip_id(args, num_args);
	}

	else {
		printf("未知指令：'%s'。輸入 'help' 查看可用指令。\n", command);
	}
}