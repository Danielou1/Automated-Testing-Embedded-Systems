#include "unity.h"
#include "gyro.h"
#include "bsp_mock.h"
#include "unity_hooks.h"

void gyro_setUp(void)
{
    bsp_mock_reset();
}

void gyro_tearDown(void)
{
}

void gyro_register_hooks(void)
{
    unity_set_hooks(gyro_setUp, gyro_tearDown);
}

void test_gyro_init_success(void)
{
    bsp_mock_set_gyro_init_result(GYRO_OK);
    TEST_ASSERT_TRUE(gyro.init());
}

void test_gyro_init_failure(void)
{
    bsp_mock_set_gyro_init_result(GYRO_ERROR);
    TEST_ASSERT_FALSE(gyro.init());
}

void test_gyro_read_xyz_conversion(void)
{
    /* BSP returns values in mdps. Driver converts to dps by dividing by 1000. */
    bsp_mock_set_gyro_xyz(1000.0f, -2500.0f, 0.0f);
    
    float x, y, z;
    TEST_ASSERT_TRUE(gyro.read_xyz(&x, &y, &z));
    
    TEST_ASSERT_EQUAL_FLOAT(1.0f, x);
    TEST_ASSERT_EQUAL_FLOAT(-2.5f, y);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, z);
}

void gyro_register_tests(void)
{
    RUN_TEST(test_gyro_init_success);
    RUN_TEST(test_gyro_init_failure);
    RUN_TEST(test_gyro_read_xyz_conversion);
}
