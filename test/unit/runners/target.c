#include "unity.h"
#include "debug.h"
#include "stm32f4xx_hal.h"
#include "unity_config.h"

void SystemClock_Config(void);

void dummy_register_hooks(void);
void debug_register_hooks(void);
void gyro_register_hooks(void);
void fan_register_hooks(void);
void test_unity_register_hooks(void);

void dummy_register_tests(void);
void debug_register_tests(void);
void gyro_register_tests(void);
void fan_register_tests(void);
void test_unity_register_tests(void);

typedef void (*UnityRegisterFn)(void);

/**
 * @brief This function is required by HAL and used for timekeeping in tests.
 *        HAL_IncTick() is called to update the HAL tick count, which is used by
 *        HAL_Delay() and other HAL timing functions. 
 * @note In a real application, the SysTick handler would also need to call the FreeRTOS tick handler (e.g., xPortSysTickHandler())
 *       if the FreeRTOS scheduler is running, to allow FreeRTOS to manage task scheduling and timeouts. 
 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}

/**
 * @brief Runs a group of unit tests.
 * @param name The name of the test group.
 * @param register_hooks Function pointer to register hook functions.
 * @param register_tests Function pointer to register test functions.
 */
static void run_test_group(const char *name, UnityRegisterFn register_hooks, UnityRegisterFn register_tests)
{
    unity_uart_output_string("\r\n[GROUP] ");
    unity_uart_output_string(name);
    unity_uart_output_string("\r\n");

    register_hooks();
    register_tests();
}

int main(void)
{
    // Initialise the HAL and system clock before running tests
    HAL_Init();
    SystemClock_Config();

    // Initialise debug UART for test output and logging during tests
    debug_init();

    unity_uart_output_string("\r\n=== Target Unit Tests ===\r\n");

    // Run tests
    UNITY_BEGIN();

    run_test_group("dummy", dummy_register_hooks, dummy_register_tests);
    run_test_group("debug", debug_register_hooks, debug_register_tests);
    run_test_group("gyro", gyro_register_hooks, gyro_register_tests);
    run_test_group("fan", fan_register_hooks, fan_register_tests);
    run_test_group("unity", test_unity_register_hooks, test_unity_register_tests);

    int result = UNITY_END();
    unity_uart_output_string("\r\n=== Target Unit Tests Done ===\r\n");

    while (1) {
        (void)result;
    }
}
