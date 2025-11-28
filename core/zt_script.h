#ifndef __ZT_SCRIPT_H__
#define __ZT_SCRIPT_H__
#include <stdint.h>
#include <stdbool.h>
#include <windows.h>

enum {
    FORMATMOD_NON_HT,
    FORMATMOD_NON_HT_DUP_OFDM,
    FORMATMOD_HT_MF,
    FORMATMOD_HT_GF,
    FORMATMOD_VHT,
    FORMATMOD_HE_SU,
    FORMATMOD_HE_MU,
    FORMATMOD_HE_ER,
};


int regw(struct hif_node_st* hif_node, uint32_t addr, uint32_t value);
int regr(struct hif_node_st* hif_node, uint32_t addr, uint32_t* value);


// new api
int native_mp_set_power_code(void* handle, uint8_t wf0_2g_power, uint8_t wf0_5g_power, uint8_t wf1_2g_power, uint8_t wf1_5g_power);
int native_mp_get_power_code(void* handle, uint8_t* wf0_2g_power, uint8_t* wf0_5g_power, uint8_t* wf1_2g_power, uint8_t* wf1_5g_power);
int native_mp_set_lpf_code(void* handle, uint8_t rate_idx, uint8_t power_idx);
int native_mp_get_lpf_code(void* handle, uint8_t rate_idx, uint8_t* power_idx);

int native_mp_blue_tx_start(void* handle, uint16_t mode, uint16_t idx);
int native_mp_blue_tx_stop(void* handle, uint16_t mode);


#endif // __ZT_SCRIPT_H__