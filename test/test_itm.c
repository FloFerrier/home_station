#include "itm.h"
#include "mock_core_cm4.h"
#include "unity.h"

void setUp(void) {}

void tearDown(void) {}

void test_itm_should_be_initialized(void) { TEST_ASSERT_TRUE(itm_init()); }

void test_itm_should_send_each_character(void) {
    ITM_SendChar_ExpectAndReturn((uint32_t)'a', (uint32_t)'a');
    ITM_SendChar_ExpectAndReturn((uint32_t)'b', (uint32_t)'b');
    ITM_SendChar_ExpectAndReturn((uint32_t)'c', (uint32_t)'c');

    TEST_ASSERT_TRUE(itm_send("abc"));
}

void test_itm_should_send_empty_message(void) {
    TEST_ASSERT_TRUE(itm_send(""));
}

void test_itm_should_fail_with_null_format(void) {
    TEST_ASSERT_FALSE(itm_send(NULL));
}
