#include "unity.h"
#include "debug.h"
#include "stm32f4xx_hal.h"
#include "unity_config.h"

void SystemClock_Config(void);

void dummy_register_hooks(void);
void test_unity_register_hooks(void);

void dummy_register_tests(void);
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

    debug_init();

    unity_uart_output_string("\r\n=== Target Unit Tests ===\r\n");

    // Run tests
    UNITY_BEGIN();

    run_test_group("dummy", dummy_register_hooks, dummy_register_tests);
    run_test_group("unity", test_unity_register_hooks, test_unity_register_tests);

    int result = UNITY_END();
    unity_uart_output_string("\r\n=== Target Unit Tests Done ===\r\n");

    while (1) {
        (void)result;
    }
}
