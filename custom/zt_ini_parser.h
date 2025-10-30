/**
 ****************************************************************************************
 *
 * @file zt_ini_parser.h
 *
 * Copyright (c) 2023-2024 Shandong ZTop Microelectronics Co., Ltd
 *
 ****************************************************************************************
 */

#ifndef INI_PARSER_H
#define INI_PARSER_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stddef.h>

#define MAX_LINE_LENGTH 2048
#define HASH_TABLE_SIZE 1024

enum value_type {
    INI_INTEGER,
    INI_FLOAT,
    INI_STRING,
    INI_ARRAY
};

struct array_value {
    char **items;
    size_t count;
};

union ini_value {
    long int_value;
    double float_value;
    char *string_value;
    struct array_value array_value;
};

struct key_value_node {
    char *key;
    enum value_type type;
    union ini_value value;
    struct key_value_node *next;
};

struct ini_section {
    char *name;
    struct key_value_node *table[HASH_TABLE_SIZE];
};

struct ini_file {
    struct ini_section *sections;
    size_t count;
};

#endif

