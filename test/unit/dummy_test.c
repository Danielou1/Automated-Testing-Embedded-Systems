#include "unity.h"
#include "dummy.h"
#include "unity_hooks.h"

void dummy_setUp(void)
{
    TEST_ASSERT_EQUAL_INT(1, 1);
}

void dummy_tearDown(void)
{
}

void dummy_register_hooks(void)
{
    unity_set_hooks(dummy_setUp, dummy_tearDown);
}

void dummy_test_one_equals_one(void)
{
    TEST_ASSERT_EQUAL_INT(1, 1);
}

void dummy_test_add(void)
{
    TEST_ASSERT_EQUAL_INT(3, dummy_add(1, 2));
}

void dummy_register_tests(void)
{
    RUN_TEST(dummy_test_one_equals_one);
    RUN_TEST(dummy_test_add);
}