#include "unity.h"
#include "debug.h"
#include "stm32f4xx_hal.h"

void SystemClock_Config(void);

void dummy_register_hooks(void);
void test_unity_register_hooks(void);

void dummy_register_tests(void);
void test_unity_register_tests(void);

int main(void)
{
    // Initialise the HAL and system clock before running tests
    HAL_Init();
    SystemClock_Config();

    debug_init();

    // Run tests
    UNITY_BEGIN();
    
    // Dummy tests
    dummy_register_hooks();
    dummy_register_tests();

    // Test Unity tests
    test_unity_register_hooks();
    test_unity_register_tests();

    int result = UNITY_END();

    while (1) {
        (void)result;
    }
}