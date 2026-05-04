#include "unity.h"
#include "dummy.h"

void setUp(void) {
}
void tearDown(void) {}

void test_one_equals_one(void)
{
    TEST_ASSERT_EQUAL_INT(1, 1);
}

void test_dummy_add(void)
{
    TEST_ASSERT_EQUAL_INT(3, dummy_add(1, 2));
}

void register_tests(void)
{
    RUN_TEST(test_one_equals_one);
    RUN_TEST(test_dummy_add);
}