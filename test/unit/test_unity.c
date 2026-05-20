#include "unity.h"
#include "dummy.h"
#include "unity_hooks.h"

void test_unity_SetUp(void) {
    TEST_ASSERT_EQUAL_INT(2, 2);
}

void test_unity_TearDown(void) {}

void test_unity_register_hooks(void)
{
    unity_set_hooks(test_unity_SetUp, test_unity_TearDown);
}

void test_one_equals_one(void)
{
    TEST_ASSERT_EQUAL_INT(1, 1);
}

void test_dummy_add(void)
{
    TEST_ASSERT_EQUAL_INT(3, dummy_add(1, 2));
}

void test_unity_register_tests(void)
{
    RUN_TEST(test_one_equals_one);
    RUN_TEST(test_dummy_add);
}