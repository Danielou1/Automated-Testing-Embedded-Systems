#include "hal_uart_mock.h"

#include <string.h>

#include "hw_mock.h"

static UART_HandleTypeDef last_uart_init;
static UART_HandleTypeDef *last_uart_tx_handle;
static uint8_t last_uart_tx_data[128];
static uint16_t last_uart_tx_len;
static uint32_t last_uart_tx_timeout;

void hal_uart_mock_reset(void)
{
    last_uart_init = (UART_HandleTypeDef){0};
    last_uart_tx_handle = NULL;
    memset(last_uart_tx_data, 0, sizeof(last_uart_tx_data));
    last_uart_tx_len = 0;
    last_uart_tx_timeout = 0;
}

const UART_HandleTypeDef *hal_uart_mock_last_init(void)
{
    return &last_uart_init;
}

const UART_HandleTypeDef *hal_uart_mock_last_transmit_handle(void)
{
    return last_uart_tx_handle;
}

const uint8_t *hal_uart_mock_last_transmit_data(void)
{
    return last_uart_tx_data;
}

uint16_t hal_uart_mock_last_transmit_len(void)
{
    return last_uart_tx_len;
}

uint32_t hal_uart_mock_last_transmit_timeout(void)
{
    return last_uart_tx_timeout;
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

HAL_StatusTypeDef __real_HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef __real_HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                           uint32_t timeout);

HAL_StatusTypeDef __wrap_HAL_UART_Init(UART_HandleTypeDef *huart)
{
    if (hw_mock_is_enabled()) {
        last_uart_init = *huart;
        return HAL_OK;
    }

    return __real_HAL_UART_Init(huart);
}

HAL_StatusTypeDef __wrap_HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                           uint32_t timeout)
{
    if (hw_mock_is_enabled()) {
        mock_record_uart_transmit(huart, data, len, timeout);
        return HAL_OK;
    }

    return __real_HAL_UART_Transmit(huart, data, len, timeout);
}
