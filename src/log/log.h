/**
 * @file
 */

#ifndef LOG_H
#define LOG_H

#include <stdbool.h>

typedef enum
{
    LOG_LEVEL_TRACE = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
} log_level_e;

typedef bool (*log_writer_t)(const char* format, ...);
void log_init(log_writer_t writer);
void log_setLevel(log_level_e level);
log_level_e log_getLevel(void);
bool log_isEnabled(log_level_e level);
const char *log_levelToString(log_level_e level);
bool log_send(log_level_e level, const char *format, ...);

#ifndef NDEBUG
#define log_trace(fmt, ...) \
    log_send(LOG_LEVEL_TRACE, "[LOG][TRACE]" fmt, ##__VA_ARGS__)
#define log_info(fmt, ...) \
    log_send(LOG_LEVEL_INFO, "[LOG][INFO]" fmt, ##__VA_ARGS__)
#define log_warn(fmt, ...) \
    log_send(LOG_LEVEL_WARN, "[LOG][WARN]" fmt, ##__VA_ARGS__)
#define log_error(fmt, ...) \
    log_send(LOG_LEVEL_ERROR, "[LOG][ERROR]" fmt, ##__VA_ARGS__)
#else
#define log_trace(...) ((void)0)
#define log_info(...) ((void)0)
#define log_warn(...) ((void)0)
#define log_error(...) ((void)0)
#endif

#endif /* LOG_H */
