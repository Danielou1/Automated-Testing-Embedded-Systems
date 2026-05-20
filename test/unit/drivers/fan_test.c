#include "unity.h"
#include "fan.h"
#include "hw_mock.h"
#include "hal_tim_mock.h"
#include "unity_hooks.h"

/* Expose the internal fan struct for testing */
extern FanInterface_t fan;

/* Forward declare the ISR */
void fan_tim2_irq_handler(void);
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim);

/* Setup and Teardown */
void fan_setUp(void) {
    /* Reset mock state before each test */
    hw_mock_reset();
    hw_mock_enable();
}

void fan_tearDown(void) {
}

/* --- Tests --- */

void test_fan_driver_init_success(void) {
    /* fan.init() should return true as all our mocks return HAL_OK */
    TEST_ASSERT_TRUE(fan.init());
}

void test_fan_set_duty_clamping(void) {
    /* 1. Test nominal value: 50% */
    /* Calculation: 50 * (1200 / 100) = 600 */
    fan.set_duty(50.0F);
    TEST_ASSERT_EQUAL_UINT32(600, hal_tim_mock_get_last_pwm_pulse());

    /* 2. Test low clamping: -10% -> 0% */
    fan.set_duty(-10.0F);
    TEST_ASSERT_EQUAL_UINT32(0, hal_tim_mock_get_last_pwm_pulse());

    /* 3. Test high clamping: 110% -> 100% */
    /* Calculation: 100 * (1200 / 100) = 1200 */
    fan.set_duty(110.0F);
    TEST_ASSERT_EQUAL_UINT32(1200, hal_tim_mock_get_last_pwm_pulse());

    /* 4. Test boundary: 0% */
    fan.set_duty(0.0F);
    TEST_ASSERT_EQUAL_UINT32(0, hal_tim_mock_get_last_pwm_pulse());

    /* 5. Test boundary: 100% */
    fan.set_duty(100.0F);
    TEST_ASSERT_EQUAL_UINT32(1200, hal_tim_mock_get_last_pwm_pulse());
}

void test_fan_get_rpm_calculation(void) {
    TIM_HandleTypeDef htim2 = { .Instance = TIM2, .Channel = HAL_TIM_ACTIVE_CHANNEL_1 };
    
    /* Initially, RPM should be 0 */
    fan.reset_tacho();
    TEST_ASSERT_EQUAL_UINT16(0, fan.get_rpm());

    /* Simulate first edge */
    hal_tim_mock_set_tick(1000);
    hal_tim_mock_set_captured_value(1000000); /* 1s in us */
    HAL_TIM_IC_CaptureCallback(&htim2);

    /* Still 0 RPM after only one edge */
    TEST_ASSERT_EQUAL_UINT16(0, fan.get_rpm());

    /* Simulate second edge 10ms later (10,000 us) */
    hal_tim_mock_set_tick(1010);
    hal_tim_mock_set_captured_value(1010000); 
    HAL_TIM_IC_CaptureCallback(&htim2);

    /* RPM = 60,000,000 / (2 * 10,000) = 3000 RPM */
    TEST_ASSERT_EQUAL_UINT16(3000, fan.get_rpm());
}

void test_fan_get_rpm_stale_data(void) {
    TIM_HandleTypeDef htim2 = { .Instance = TIM2, .Channel = HAL_TIM_ACTIVE_CHANNEL_1 };
    
    /* Setup a valid RPM: 3000 RPM */
    hal_tim_mock_set_tick(1000);
    hal_tim_mock_set_captured_value(1000000);
    HAL_TIM_IC_CaptureCallback(&htim2);
    hal_tim_mock_set_tick(1010);
    hal_tim_mock_set_captured_value(1010000);
    HAL_TIM_IC_CaptureCallback(&htim2);
    TEST_ASSERT_EQUAL_UINT16(3000, fan.get_rpm());

    /* Advance time by 501ms (> FAN_RPM_STALE_US which is 500ms) */
    hal_tim_mock_set_tick(1010 + 501);
    
    /* RPM should now be 0 because data is stale */
    TEST_ASSERT_EQUAL_UINT16(0, fan.get_rpm());
}

void fan_register_hooks(void)
{
    unity_set_hooks(fan_setUp, fan_tearDown);
}

void fan_register_tests(void)
{
    RUN_TEST(test_fan_driver_init_success);
    RUN_TEST(test_fan_set_duty_clamping);
    RUN_TEST(test_fan_get_rpm_calculation);
    RUN_TEST(test_fan_get_rpm_stale_data);
}
