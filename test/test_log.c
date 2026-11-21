#include "unity.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "log.h"

#define TEST_MESSAGE_LEN_MAX (128u)

static char writtenMessage[TEST_MESSAGE_LEN_MAX] = "";
static unsigned int writeCount = 0u;

static bool fakeWriter(const char *format, ...) {
    va_list args;
    va_start(args, format);
    (void)vsnprintf(writtenMessage, TEST_MESSAGE_LEN_MAX, format, args);
    va_end(args);
    writeCount++;
    return true;
}

void setUp(void) {
    writeCount = 0u;
    writtenMessage[0] = '\0';
    log_init(fakeWriter);
}

void tearDown(void) {}

void test_log_should_start_at_trace_level(void) {
    TEST_ASSERT_EQUAL(LOG_LEVEL_TRACE, log_getLevel());
}

void test_log_trace_should_be_written_at_trace_level(void) {
    log_setLevel(LOG_LEVEL_TRACE);

    log_trace("trace message\r\n");

    TEST_ASSERT_EQUAL_UINT(1u, writeCount);
    TEST_ASSERT_EQUAL_STRING("[LOG][TRACE]trace message\r\n", writtenMessage);
}

void test_log_trace_should_be_filtered_at_info_level(void) {
    log_setLevel(LOG_LEVEL_INFO);

    log_trace("trace message\r\n");

    TEST_ASSERT_EQUAL_UINT(0u, writeCount);
}

void test_log_info_should_be_written_at_trace_level(void) {
    log_setLevel(LOG_LEVEL_TRACE);

    log_info("info message\r\n");

    TEST_ASSERT_EQUAL_UINT(1u, writeCount);
    TEST_ASSERT_EQUAL_STRING("[LOG][INFO]info message\r\n", writtenMessage);
}

void test_log_info_should_be_written_at_info_level(void) {
    log_setLevel(LOG_LEVEL_INFO);

    log_info("info message\r\n");

    TEST_ASSERT_EQUAL_UINT(1u, writeCount);
    TEST_ASSERT_EQUAL_STRING("[LOG][INFO]info message\r\n", writtenMessage);
}

void test_log_info_should_be_filtered_at_warn_level(void) {
    log_setLevel(LOG_LEVEL_WARN);

    log_info("info message\r\n");

    TEST_ASSERT_EQUAL_UINT(0u, writeCount);
}

void test_log_warn_should_be_written_at_warn_level(void) {
    log_setLevel(LOG_LEVEL_WARN);

    log_warn("warn message\r\n");

    TEST_ASSERT_EQUAL_UINT(1u, writeCount);
    TEST_ASSERT_EQUAL_STRING("[LOG][WARN]warn message\r\n", writtenMessage);
}

void test_log_warn_should_be_filtered_at_error_level(void) {
    log_setLevel(LOG_LEVEL_ERROR);

    log_warn("warn message\r\n");

    TEST_ASSERT_EQUAL_UINT(0u, writeCount);
}

void test_log_error_should_be_written_at_error_level(void) {
    log_setLevel(LOG_LEVEL_ERROR);

    log_error("error message\r\n");

    TEST_ASSERT_EQUAL_UINT(1u, writeCount);
    TEST_ASSERT_EQUAL_STRING("[LOG][ERROR]error message\r\n", writtenMessage);
}

void test_log_should_format_message(void) {
    log_setLevel(LOG_LEVEL_WARN);

    log_warn("value=%d\r\n", 42);

    TEST_ASSERT_EQUAL_STRING("[LOG][WARN]value=42\r\n", writtenMessage);
}

void test_log_is_enabled_should_depend_on_level(void) {
    log_setLevel(LOG_LEVEL_WARN);

    TEST_ASSERT_FALSE(log_isEnabled(LOG_LEVEL_TRACE));
    TEST_ASSERT_FALSE(log_isEnabled(LOG_LEVEL_INFO));
    TEST_ASSERT_TRUE(log_isEnabled(LOG_LEVEL_WARN));
    TEST_ASSERT_TRUE(log_isEnabled(LOG_LEVEL_ERROR));
}

void test_log_level_to_string(void) {
    TEST_ASSERT_EQUAL_STRING("trace", log_levelToString(LOG_LEVEL_TRACE));
    TEST_ASSERT_EQUAL_STRING("info", log_levelToString(LOG_LEVEL_INFO));
    TEST_ASSERT_EQUAL_STRING("warn", log_levelToString(LOG_LEVEL_WARN));
    TEST_ASSERT_EQUAL_STRING("error", log_levelToString(LOG_LEVEL_ERROR));
    TEST_ASSERT_EQUAL_STRING("unknown", log_levelToString((log_level_e)42));
}

void test_log_set_level_should_ignore_invalid_level(void) {
    log_setLevel(LOG_LEVEL_WARN);

    log_setLevel((log_level_e)42);

    TEST_ASSERT_EQUAL(LOG_LEVEL_WARN, log_getLevel());
}

void test_log_should_fail_without_writer(void) {
    log_setLevel(LOG_LEVEL_TRACE);
    log_init(NULL);

    TEST_ASSERT_FALSE(log_warn("warn message\r\n"));
}

void test_log_should_fail_with_null_format(void) {
    log_setLevel(LOG_LEVEL_TRACE);

    TEST_ASSERT_FALSE(log_send(LOG_LEVEL_WARN, NULL));
}
