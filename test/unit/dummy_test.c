#include "unity.h"
#include "dummy.h"

void setUp(void) {
}
void tearDown(void) {}

void dummy_test_one_equals_one(void)
{
    TEST_ASSERT_EQUAL_INT(1, 1);
}

void dummy_test_add(void)
{
    TEST_ASSERT_EQUAL_INT(3, dummy_add(1, 2));
}

void register_tests(void)
{
    RUN_TEST(dummy_test_one_equals_one);
    RUN_TEST(dummy_test_add);
}