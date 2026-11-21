/**
 * @file
 */

#include "log.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

#define LOG_BUFFER_LEN_MAX (512u)

static log_level_e log_level = LOG_LEVEL_TRACE;
static log_writer_t log_writer = NULL;
static char log_buffer[LOG_BUFFER_LEN_MAX] = "";

void log_init(log_writer_t writer) {
    log_writer = writer;
}

void log_setLevel(log_level_e level) {
    if ((level >= LOG_LEVEL_TRACE) && (level <= LOG_LEVEL_ERROR)) {
        log_level = level;
    }
}

log_level_e log_getLevel(void) { return log_level; }

bool log_isEnabled(log_level_e level) {
    return ((level >= log_level) ? true : false);
}

const char *log_levelToString(log_level_e level) {
    switch (level) {
        case LOG_LEVEL_TRACE:
            return "trace";
        case LOG_LEVEL_INFO:
            return "info";
        case LOG_LEVEL_WARN:
            return "warn";
        case LOG_LEVEL_ERROR:
            return "error";
        default:
            return "unknown";
    }
}

bool log_send(log_level_e level, const char *format, ...) {
    if (log_isEnabled(level) == false) {
        return true;
    }
    if ((log_writer == NULL) || (format == NULL)) {
        return false;
    }

    va_list args;
    va_start(args, format);
    int length = vsnprintf(log_buffer, LOG_BUFFER_LEN_MAX, format, args);
    va_end(args);
    if (length < 0) {
        return false;
    }

    return log_writer(log_buffer);
}
