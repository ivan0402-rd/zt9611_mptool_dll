/**
 * Log Define
 *
 * Copyright (C) 2023-2024
 *
 */

#ifndef __ZT_LOG_H__
#define __ZT_LOG_H__

#include <stdio.h>

#define LOG_ERR_LABLE_STRING        "[ERROR]"
#define LOG_WARNING_LABLE_STRING    "[WARN]"
#define LOG_INFO_LABLE_STRING       "[INFO]"
#define LOG_DEBUG_LABLE_STRING      "[DEBUG]"

#define LOG_FILE                    __FILE__
#define LOG_FUNC                    __func__
#define LOG_LINE                    __LINE__

#define ZTOP_LOG_DEBUG                0x01U
#define ZTOP_LOG_INFO                 0x02U
#define ZTOP_LOG_WARN                 0x04U
#define ZTOP_LOG_ERROR                0x08U
#define ZTOP_LOG_MASK                 0x0FU

#define ZTOP_LOG_LEVEL                (ZTOP_LOG_INFO | ZTOP_LOG_WARN | ZTOP_LOG_ERROR)

#ifndef ZTOP_LOG_LEVEL
#define ZTOP_LOG_LEVEL                0
#endif

#define ZTOP_LOG_NEWLINE              "\n"

/* standard output */
#define std_out_log(format, ...)    printf(format, ##__VA_ARGS__);

#if (ZTOP_LOG_LEVEL & ZTOP_LOG_DEBUG)
#define ztop_log_dbg(fmt, ...)    std_out_log(LOG_DEBUG_LABLE_STRING fmt ZTOP_LOG_NEWLINE, ##__VA_ARGS__)
#else
#define ztop_log_dbg(fmt, ...)
#endif

#if (ZTOP_LOG_LEVEL & ZTOP_LOG_INFO)
#define ztop_log_info(fmt, ...)    std_out_log(LOG_INFO_LABLE_STRING fmt ZTOP_LOG_NEWLINE, ##__VA_ARGS__)
#else
#define ztop_log_info(fmt, ...)
#endif

#if (ZTOP_LOG_LEVEL & ZTOP_LOG_WARN)
#define ztop_log_warn(fmt, ...)    std_out_log(LOG_WARNING_LABLE_STRING fmt ZTOP_LOG_NEWLINE, ##__VA_ARGS__)
#else
#define ztop_log_warn(fmt, ...)
#endif

#if (ZTOP_LOG_LEVEL & ZTOP_LOG_ERROR)
#define ztop_log_err(fmt, ...)    std_out_log(LOG_ERR_LABLE_STRING fmt ZTOP_LOG_NEWLINE, ##__VA_ARGS__)
#else
#define ztop_log_err(fmt, ...)
#endif


#endif /* end for __LOG_H__ */

