#include "unity.h"
#include "debug.h"
#include "unity_hooks.h"
#include "hal_gpio_mock.h"
#include "hal_uart_mock.h"
#include "hw_mock.h"

void debug_setUp(void)
{
    hw_mock_reset();
    hw_mock_enable();
}

void debug_tearDown(void)
{
    hw_mock_disable();
}

void debug_register_hooks(void)
{
    unity_set_hooks(debug_setUp, debug_tearDown);
}

void debug_test_init_configures_uart1(void)
{
    debug_init();

    const GPIO_InitTypeDef *gpio = hal_gpio_mock_last_init();
    const UART_HandleTypeDef *uart = hal_uart_mock_last_init();

    TEST_ASSERT_EQUAL_PTR(GPIOA, hal_gpio_mock_last_port());
    TEST_ASSERT_EQUAL_UINT32(GPIO_PIN_9 | GPIO_PIN_10, gpio->Pin);
    TEST_ASSERT_EQUAL_UINT32(GPIO_MODE_AF_PP, gpio->Mode);
    TEST_ASSERT_EQUAL_UINT32(GPIO_PULLUP, gpio->Pull);
    TEST_ASSERT_EQUAL_UINT32(GPIO_SPEED_FREQ_VERY_HIGH, gpio->Speed);
    TEST_ASSERT_EQUAL_UINT32(GPIO_AF7_USART1, gpio->Alternate);

    TEST_ASSERT_EQUAL_PTR(USART1, uart->Instance);
    TEST_ASSERT_EQUAL_UINT32(115200, uart->Init.BaudRate);
    TEST_ASSERT_EQUAL_UINT32(UART_WORDLENGTH_8B, uart->Init.WordLength);
    TEST_ASSERT_EQUAL_UINT32(UART_STOPBITS_1, uart->Init.StopBits);
    TEST_ASSERT_EQUAL_UINT32(UART_PARITY_NONE, uart->Init.Parity);
    TEST_ASSERT_EQUAL_UINT32(UART_MODE_TX_RX, uart->Init.Mode);
    TEST_ASSERT_EQUAL_UINT32(UART_HWCONTROL_NONE, uart->Init.HwFlowCtl);
    TEST_ASSERT_EQUAL_UINT32(UART_OVERSAMPLING_16, uart->Init.OverSampling);
}

void debug_test_uart_send_transmits_buffer(void)
{
    const char msg[] = "abc";

    debug_init();
    debug_uart_send(msg, 3);

    TEST_ASSERT_NOT_NULL(hal_uart_mock_last_transmit_handle());
    TEST_ASSERT_EQUAL_UINT16(3, hal_uart_mock_last_transmit_len());
    TEST_ASSERT_EQUAL_UINT32(HAL_MAX_DELAY, hal_uart_mock_last_transmit_timeout());
    TEST_ASSERT_EQUAL_MEMORY(msg, hal_uart_mock_last_transmit_data(), 3);
}

void debug_register_tests(void)
{
    RUN_TEST(debug_test_init_configures_uart1);
    RUN_TEST(debug_test_uart_send_transmits_buffer);
}
