#ifndef CUSTOM_ZT9612_DEFAULT_H
#define CUSTOM_ZT9612_DEFAULT_H

#pragma pack(1)
#define XTAL_MAX_LVL  13
struct ztop_ini_data {
    uint8_t xtal_offset_flag;
    int8_t xtal_offset_val[XTAL_MAX_LVL];
    int16_t xtal_temp_th[XTAL_MAX_LVL - 1];

    uint8_t rate_2g_dbb_code_flag;
    union {
        uint8_t rate_2g_dbb_code_u8[24];
        uint32_t rate_2g_dbb_code_u32[6];
    } rate_2g_dbb_code;

    uint8_t rate_5g_dbb_code_flag;
    union {
        uint8_t rate_5g_dbb_code_u8[24];
        uint32_t rate_5g_dbb_code_u32[6];
    } rate_5g_dbb_code;

    uint8_t rate_2g_txlpf_code_flag;
    uint8_t rate_2g_txlpf_code[24];

    uint8_t rate_5g_txlpf_code_flag;
    uint8_t rate_5g_txlpf_code[24];
};
#pragma pack()

/* SECTION */
#define XTAL_OFFSET_SECTION                 "xtal_offset"
#define xtal_offset_num_set_str(i, buf) do { \
    const char prefix_str[] = "xtal_offset"; \
    const char fmt[] = "_%d"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, i); \
} while(0)

#define XTAL_OFFSET_TEMP_TH_SECTION         "xtal_temp_threshold"
#define xtal_temp_num_set_str(i, buf) do { \
    const char prefix_str[] = "xtal_temp"; \
    const char fmt[] = "_%d"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, i); \
} while(0)

#define DBB_CODE_2G_SECTION                 "dbb_code_2g"
#define dbb_code_2g_num_set_str(key, buf) do { \
    const char prefix_str[] = "rate"; \
    const char fmt[] = "_%s_2g_dbb_code"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, key); \
} while(0)
#define DBB_CODE_5G_SECTION                 "dbb_code_5g"
#define dbb_code_5g_num_set_str(key, buf) do { \
    const char prefix_str[] = "rate"; \
    const char fmt[] = "_%s_5g_dbb_code"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, key); \
} while(0)

#define TXLPF_CODE_2G_SECTION               "txlpf_code_2g"
#define txlpf_code_2g_num_set_str(key, buf) do { \
    const char prefix_str[] = "rate"; \
    const char fmt[] = "_%s_2g_txlpf_code"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, key); \
} while(0)
#define TXLPF_CODE_5G_SECTION               "txlpf_code_5g"
#define txlpf_code_5g_num_set_str(key, buf) do { \
    const char prefix_str[] = "rate"; \
    const char fmt[] = "_%s_5g_txlpf_code"; \
    memcpy(buf, prefix_str, sizeof(prefix_str)-1); \
    sprintf(buf + sizeof(prefix_str)-1, fmt, key); \
} while(0)

#endif
