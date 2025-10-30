/**
 ****************************************************************************************
 *
 * @file zt_ini_file.c
 *
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 *
 ****************************************************************************************
 */
#include <Windows.h>
#include "ztop_mp.h"
#include "zt_ini_parser.h"
#include "products.h"

#define FNV_OFFSET_BASIS        2166136261u
#define FNV_PRIME               16777619u

#ifdef _WIN32
#define zt_ini_strdup(str) _strdup(str)
#else
#define zt_ini_strdup(str) strdup(str)
#endif

int zt_ini_file_exists(const char *filename)
{
    DWORD dwAttrib = GetFileAttributesA(filename);
    
    // 检查是否为有效文件属性且不是目录
    return (dwAttrib != INVALID_FILE_ATTRIBUTES && 
           !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

static char *zt_ini_strndup(const char *s, size_t n)
{
    size_t len = 0;
    const char *p = s;
    char *new_str = NULL;

    while (len < n && *p) {
        len++;
        p++;
    }

    new_str = (char *)malloc(len + 1);
    if (new_str) {
        memcpy(new_str, s, len);
        new_str[len] = '\0';
    }
    return new_str;
}

static uint32_t zt_ini_hash(const char *key)
{
    uint32_t hash_value = FNV_OFFSET_BASIS;
    const char *ptr = key;

    while (*ptr) {
        hash_value ^= (uint8_t)(*ptr);
        hash_value *= FNV_PRIME;
        ptr++;
    }

    return hash_value % HASH_TABLE_SIZE;
}

static struct key_value_node *zt_ini_create_kv_node(const char *key, enum value_type type, union ini_value value)
{
    struct key_value_node *node = NULL;
    struct array_value *src = NULL;
    struct array_value *dest = NULL;
    size_t i;

    node = (struct key_value_node *)malloc(sizeof(struct key_value_node));
    if (!node) return NULL;

    node->key = zt_ini_strdup(key);
    node->type = type;
    node->next = NULL;

    if (type == INI_STRING) {
        node->value.string_value = zt_ini_strdup(value.string_value);
    } else if (type == INI_ARRAY) {
        src = &value.array_value;
        dest = &node->value.array_value;
        dest->count = src->count;
        dest->items = (char **)malloc(src->count * sizeof(char *));
        if (dest->items) {
            for (i = 0; i < src->count; i++) {
                dest->items[i] = zt_ini_strdup(src->items[i]);
            }
        }
    } else {
        node->value = value;
    }

    return node;
}

static void zt_ini_free_kv_node(struct key_value_node *node)
{
    size_t i;
    struct array_value *arr;

    if (!node) return;

    free(node->key);

    if (node->type == INI_STRING) {
        free(node->value.string_value);
    } else if (node->type == INI_ARRAY) {
        arr = &node->value.array_value;
        if (arr->items) {
            for (i = 0; i < arr->count; i++) {
                free(arr->items[i]);
            }
            free(arr->items);
        }
    }

    free(node);
}

static void zt_ini_insert_kv_node(struct key_value_node **table, const char *key, enum value_type type, union ini_value value)
{
    uint32_t index = zt_ini_hash(key);
    struct key_value_node *node = zt_ini_create_kv_node(key, type, value);

    if (node) {
        node->next = table[index];
        table[index] = node;
    }
}

static struct key_value_node *zt_ini_find_kv_node(struct key_value_node **table, const char *key)
{
    uint32_t index = zt_ini_hash(key);
    struct key_value_node *current = table[index];

    while (current) {
        if (strcmp(current->key, key) == 0) {
            return current;
        }
        current = current->next;
    }

    return NULL;
}

static char *zt_ini_unescape_string(const char *str)
{
    size_t len = strlen(str);
    char *result = (char *)malloc(len * 2 + 1);
    char *ptr = result;

    if (!result) return NULL;

    while (*str) {
        if (*str == '\\') {
            str++;
            switch (*str) {
                case 'n': *ptr++ = '\n'; break;
                case 't': *ptr++ = '\t'; break;
                case 'r': *ptr++ = '\r'; break;
                case '"': *ptr++ = '"'; break;
                case '\\': *ptr++ = '\\'; break;
                default: *ptr++ = '\\'; *ptr++ = *str; break;
            }
        }
        else {
            *ptr++ = *str;
        }
        str++;
    }

    *ptr = '\0';
    result = realloc(result, ptr - result + 1);
    return result;
}

static struct array_value zt_ini_parse_array(const char *str, size_t *count)
{
    char *input = NULL;
    char *token = NULL;
    char *start = NULL;
    char *end = NULL;
    struct array_value result;
    size_t capacity = 0;

    *count = 0;
    result.items = NULL;
    result.count = 0;
    input = zt_ini_strdup(str);

    if (input[0] == '[') {
        memmove(input, input + 1, strlen(input));
    }
    if (input[strlen(input) - 1] == ']') {
        input[strlen(input) - 1] = '\0';
    }

    token = strtok(input, ",");
    while (token) {
        start = token;
        end = token + strlen(token) - 1;
        while (isspace(*start)) start++;
        while (end > start && isspace(*end)) end--;
        *(end + 1) = '\0';

        if (*count >= capacity) {
            capacity = (capacity == 0) ? 4 : capacity * 2;
            result.items = realloc(result.items, capacity * sizeof(char *));
        }

        result.items[*count] = zt_ini_strdup(start);
        (*count)++;

        token = strtok(NULL, ",");
    }

    result.count = *count;
    free(input);
    return result;
}

static union ini_value zt_ini_parse_value(char *input, enum value_type *type)
{
    char *endptr = NULL;
    long int_val = 0;
    double float_val = 0.0;
    size_t count = 0;
    char *unescaped = NULL;
    union ini_value result;
    struct array_value arr_val;

    *type = INI_STRING;
    memset(&result, 0, sizeof(result));

    if (strncmp(input, "0x", 2) == 0 || strncmp(input, "0X", 2) == 0) {
        long hex_val = strtol(input, &endptr, 16);
        if (*endptr == '\0') {
            *type = INI_INTEGER;
            result.int_value = hex_val;
            return result;
        }
    }

    int_val = strtol(input, &endptr, 10);
    if (*endptr == '\0') {
        *type = INI_INTEGER;
        result.int_value = int_val;
        return result;
    }

    float_val = strtod(input, &endptr);
    if (*endptr == '\0') {
        *type = INI_FLOAT;
        result.float_value = float_val;
        return result;
    }

    if (input[0] == '[' && input[strlen(input)-1] == ']') {
        arr_val = zt_ini_parse_array(input, &count);
        *type = INI_ARRAY;
        result.array_value = arr_val;
        return result;
    }

    unescaped = zt_ini_unescape_string(input);
    result.string_value = unescaped ? unescaped : zt_ini_strdup(input);
    return result;
}

static struct ini_file zt_ini_parse_file(const char *filename)
{
    FILE *file = NULL;
    char line[MAX_LINE_LENGTH];
    struct ini_section *current_section = NULL;
    struct ini_file ini = { NULL, 0 };
    size_t i;

    file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    while (fgets(line, sizeof(line), file)) {
        char *clean_line = line;
        char *eq = NULL;
        char *key = NULL;
        char *value = NULL;
        char *key_end = NULL;
        char *value_end = NULL;
        enum value_type type;
        union ini_value parsed_value;

        line[strcspn(line, "\n")] = '\0';
        clean_line = line;

        if (clean_line[0] == '\0' || clean_line[0] == ';' || clean_line[0] == '#') {
            continue;
        }

        if (clean_line[0] == '[' && clean_line[strlen(clean_line)-1] == ']') {
            ini.sections = realloc(ini.sections, (ini.count + 1) * sizeof(struct ini_section));
            current_section = &ini.sections[ini.count++];

            for (i = 0; i < HASH_TABLE_SIZE; i++) {
                current_section->table[i] = NULL;
            }
            current_section->name = zt_ini_strndup(clean_line + 1, strlen(clean_line) - 2);
        } else if (current_section) {
            eq = strchr(clean_line, '=');
            if (!eq) continue;

            *eq = '\0';
            key = clean_line;
            value = eq + 1;

            key_end = key + strlen(key) - 1;
            while (isspace(*key)) key++;
            while (key_end > key && isspace(*key_end)) key_end--;
            *(key_end + 1) = '\0';

            value_end = value + strlen(value) - 1;
            while (isspace(*value)) value++;
            while (value_end > value && isspace(*value_end)) value_end--;
            *(value_end + 1) = '\0';

            if (strlen(key) == 0 || strlen(value) == 0) continue;

            parsed_value = zt_ini_parse_value(value, &type);
            zt_ini_insert_kv_node(current_section->table, key, type, parsed_value);

            if (type == INI_STRING) {
                free(parsed_value.string_value);
            } else if (type == INI_ARRAY) {
                for (i = 0; i < parsed_value.array_value.count; i++) {
                    free(parsed_value.array_value.items[i]);
                }
                free(parsed_value.array_value.items);
            }
        }
    }

    fclose(file);
    return ini;
}

void zt_ini_free_ini(struct ini_file *ini)
{
    size_t i;
    int j;
    struct key_value_node *current = NULL;
    struct key_value_node *next = NULL;

    for (i = 0; i < ini->count; i++) {
        free(ini->sections[i].name);

        for (j = 0; j < HASH_TABLE_SIZE; j++) {
            current = ini->sections[i].table[j];
            while (current) {
                next = current->next;
                zt_ini_free_kv_node(current);
                current = next;
            }
        }
    }

    free(ini->sections);
    ini->sections = NULL;
    ini->count = 0;
}

int zt_ini_has_section(const struct ini_file *ini, const char *section, size_t *find)
{
    size_t i;

    for (i = 0; i < ini->count; i++) {
        if (strcmp(ini->sections[i].name, section) == 0) {
            if (find) {
                *find = i;
            }
            return 1;
        }
    }
    return 0;
}

const struct key_value_node *zt_ini_get_value(const struct ini_file *ini, const char *section, const char *key)
{
    size_t find;
    struct key_value_node *node;

    if (zt_ini_has_section(ini, section, &find)) {
        node = zt_ini_find_kv_node(ini->sections[find].table, key);
        return node;
    }
    return NULL;
}

void zt_ini_print_ini(const struct ini_file *ini)
{
    size_t i;
    int j;
    size_t k;
    struct key_value_node *current = NULL;

    for (i = 0; i < ini->count; i++) {
        printf("[%s]\n", ini->sections[i].name);

        for (j = 0; j < HASH_TABLE_SIZE; j++) {
            current = ini->sections[i].table[j];
            while (current) {
                printf("  %s = ", current->key);

                switch (current->type) {
                    case INI_INTEGER:
                        printf("%ld\n", current->value.int_value);
                        break;
                    case INI_FLOAT:
                        printf("%f\n", current->value.float_value);
                        break;
                    case INI_STRING:
                        printf("\"%s\"\n", current->value.string_value);
                        break;
                    case INI_ARRAY:
                        printf("[");
                        for (k = 0; k < current->value.array_value.count; k++) {
                            printf("\"%s\"", current->value.array_value.items[k]);
                            if (k < current->value.array_value.count - 1) printf(", ");
                        }
                        printf("]\n");
                        break;
                }

                current = current->next;
            }
        }
    }
}

int zt_ini_parser_zt9612(const char *filename, struct ztop_ini_data *data)
{
    const struct key_value_node *node;
    struct ini_file config = zt_ini_parse_file(filename);
    char temp_buf[256];
    int i;
    const char* rate_str[24] = {
        "1M",
        "2M",
        "5M",
        "11M",
        "6M",
        "9M",
        "12M",
        "18M",
        "24M",
        "36M",
        "48M",
        "54M",
        "MCS0",
        "MCS1",
        "MCS2",
        "MCS3",
        "MCS4",
        "MCS5",
        "MCS6",
        "MCS7",
        "MCS8",
        "MCS9",
        "MCS10",
        "MCS11",
    };

    if (!data) {
        printf("err\n");
        return -1;
    }

    //printf("==== Parsed INI Contents ====\n");
    //zt_ini_print_ini(&config);
    //printf("\n");

    printf("start\n");
    if (zt_ini_has_section(&config, XTAL_OFFSET_SECTION, NULL)) {
        //printf("data->rate_2g_dbb_code_flag = 1\n");
        data->xtal_offset_flag = 1;
    }

    if (zt_ini_has_section(&config, DBB_CODE_2G_SECTION, NULL)) {
        //printf("data->rate_2g_dbb_code_flag = 1\n");
        data->rate_2g_dbb_code_flag = 1;
    }

    if (zt_ini_has_section(&config, DBB_CODE_5G_SECTION, NULL)) {
        data->rate_5g_dbb_code_flag = 1;
    }

    if (zt_ini_has_section(&config, TXLPF_CODE_2G_SECTION, NULL)) {
        data->rate_2g_txlpf_code_flag = 1;
    }

    if (zt_ini_has_section(&config, TXLPF_CODE_5G_SECTION, NULL)) {
        data->rate_5g_txlpf_code_flag = 1;
    }

    /* xtal_offset */
    if (data->xtal_offset_flag) {
        for (i = 0; i < XTAL_MAX_LVL; i++) {
            xtal_offset_num_set_str(i, temp_buf);
            node = zt_ini_get_value(&config, XTAL_OFFSET_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("xtal_offset_%d: %ld\n", i, node->value.int_value);
                data->xtal_offset_val[i] = node->value.int_value;
            }
        }

        for (i = 0; i < XTAL_MAX_LVL - 1; i++) {
            xtal_temp_num_set_str(i, temp_buf);
            node = zt_ini_get_value(&config, XTAL_OFFSET_TEMP_TH_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("xtal_temp_threshold_%d: %ld\n", i, node->value.int_value);
                data->xtal_temp_th[i] = node->value.int_value;
            }
        }
    }

    /* rate_2g_dbb */
    if (data->rate_2g_dbb_code_flag) {
        for (i = 0; i < 24; i++) {
            dbb_code_2g_num_set_str(rate_str[i], temp_buf);
            node = zt_ini_get_value(&config, DBB_CODE_2G_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("dbb_code_2g_%d: %ld\n", i, node->value.int_value);
                data->rate_2g_dbb_code.rate_2g_dbb_code_u8[i] = node->value.int_value;
            }
        }
    }

    /* rate_5g_dbb */
    if (data->rate_5g_dbb_code_flag) {
        for (i = 0; i < 24; i++) {
            dbb_code_5g_num_set_str(rate_str[i], temp_buf);
            node = zt_ini_get_value(&config, DBB_CODE_5G_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("dbb_code_5g_%d: %ld\n", i, node->value.int_value);
                data->rate_5g_dbb_code.rate_5g_dbb_code_u8[i] = node->value.int_value;
            }
        }
    }

    /* rate_2g_txlpf */
    if (data->rate_2g_txlpf_code_flag) {
        for (i = 0; i < 24; i++) {
            txlpf_code_2g_num_set_str(rate_str[i], temp_buf);
            node = zt_ini_get_value(&config, TXLPF_CODE_2G_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("txlpf_code_2g_%d: %ld\n", i, node->value.int_value);
                data->rate_2g_txlpf_code[i] = node->value.int_value;
            }
        }
    }

    /* rate_5g_txlpf */
    if (data->rate_5g_txlpf_code_flag) {
        for (i = 0; i < 24; i++) {
            txlpf_code_5g_num_set_str(rate_str[i], temp_buf);
            node = zt_ini_get_value(&config, TXLPF_CODE_5G_SECTION, temp_buf);
            if (node && node->type == INI_INTEGER) {
                //printf("txlpf_code_5g_%d: %ld\n", i, node->value.int_value);
                data->rate_5g_txlpf_code[i] = node->value.int_value;
            }
        }
    }

    zt_ini_free_ini(&config);
    return 0;
}

int zt_ini_custom_zt9612_priv(void *data)
{
    if (zt_ini_file_exists(CUSTOM_INI_FILE_PATH)) {
        return zt_ini_parser_zt9612(CUSTOM_INI_FILE_PATH, (struct ztop_ini_data *)data);
    }
    return -1;
}

ZT_DLL_EXPORT int zt_ini_custom_zt9612(const char *filename, void *data)
{
    struct ztop_ini_data ini_data;
    if (zt_ini_file_exists(filename)) {
        return zt_ini_parser_zt9612(filename, &ini_data);
    }

    return -1;
}

