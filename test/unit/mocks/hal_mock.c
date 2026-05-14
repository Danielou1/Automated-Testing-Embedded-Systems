#include "hal_mock.h"

#include <string.h>

#ifndef HAL_MOCK_USE_WRAP
GPIO_TypeDef mock_gpioa;
USART_TypeDef mock_usart1;
#endif

static bool mock_enabled;
static UART_HandleTypeDef last_uart_init;
static UART_HandleTypeDef *last_uart_tx_handle;
static uint8_t last_uart_tx_data[128];
static uint16_t last_uart_tx_len;
static uint32_t last_uart_tx_timeout;
static GPIO_TypeDef *last_gpio_port;
static GPIO_InitTypeDef last_gpio_init;

void hal_mock_reset(void)
{
    last_uart_init = (UART_HandleTypeDef){0};
    last_uart_tx_handle = NULL;
    memset(last_uart_tx_data, 0, sizeof(last_uart_tx_data));
    last_uart_tx_len = 0;
    last_uart_tx_timeout = 0;
    last_gpio_port = NULL;
    last_gpio_init = (GPIO_InitTypeDef){0};
}

void hal_mock_enable(void)
{
    mock_enabled = true;
}

void hal_mock_disable(void)
{
    mock_enabled = false;
}

bool hal_mock_is_enabled(void)
{
    return mock_enabled;
}

const UART_HandleTypeDef *hal_mock_last_uart_init(void)
{
    return &last_uart_init;
}

const UART_HandleTypeDef *hal_mock_last_uart_transmit_handle(void)
{
    return last_uart_tx_handle;
}

const uint8_t *hal_mock_last_uart_transmit_data(void)
{
    return last_uart_tx_data;
}

uint16_t hal_mock_last_uart_transmit_len(void)
{
    return last_uart_tx_len;
}

uint32_t hal_mock_last_uart_transmit_timeout(void)
{
    return last_uart_tx_timeout;
}

GPIO_TypeDef *hal_mock_last_gpio_port(void)
{
    return last_gpio_port;
}

const GPIO_InitTypeDef *hal_mock_last_gpio_init(void)
{
    return &last_gpio_init;
}

static void mock_record_uart_transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len, uint32_t timeout)
{
    last_uart_tx_handle = huart;
    last_uart_tx_len = len;
    last_uart_tx_timeout = timeout;

    uint16_t copy_len = len;
    if (copy_len > sizeof(last_uart_tx_data)) {
        copy_len = sizeof(last_uart_tx_data);
    }

    memcpy(last_uart_tx_data, data, copy_len);
}

#ifdef HAL_MOCK_USE_WRAP
void __real_HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init);
HAL_StatusTypeDef __real_HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef __real_HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                           uint32_t timeout);

void __wrap_HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    if (mock_enabled) {
        last_gpio_port = GPIOx;
        last_gpio_init = *GPIO_Init;
        return;
    }

    __real_HAL_GPIO_Init(GPIOx, GPIO_Init);
}

HAL_StatusTypeDef __wrap_HAL_UART_Init(UART_HandleTypeDef *huart)
{
    if (mock_enabled) {
        last_uart_init = *huart;
        return HAL_OK;
    }

    return __real_HAL_UART_Init(huart);
}

HAL_StatusTypeDef __wrap_HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                           uint32_t timeout)
{
    if (mock_enabled) {
        mock_record_uart_transmit(huart, data, len, timeout);
        return HAL_OK;
    }

    return __real_HAL_UART_Transmit(huart, data, len, timeout);
}
#else
void HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    if (mock_enabled) {
        last_gpio_port = GPIOx;
        last_gpio_init = *GPIO_Init;
    }
}

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart)
{
    if (mock_enabled) {
        last_uart_init = *huart;
    }

    return HAL_OK;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len, uint32_t timeout)
{
    if (mock_enabled) {
        mock_record_uart_transmit(huart, data, len, timeout);
    }

    return HAL_OK;
}
#endif
