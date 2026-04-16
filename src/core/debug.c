/**
 * @file debug.c
 * @brief UART1 debug output — initialisation and transmit.
 * @ingroup core
 */
#include "debug.h"

#include "stm32f4xx_hal.h"

static UART_HandleTypeDef huart1;

void debug_init(void) {
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef gpio = {0};
    gpio.Pin              = GPIO_PIN_9 | GPIO_PIN_10;
    gpio.Mode             = GPIO_MODE_AF_PP;
    gpio.Pull             = GPIO_PULLUP;
    gpio.Speed            = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate        = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &gpio);

    huart1.Instance          = USART1;
    huart1.Init.BaudRate     = 115200;
    huart1.Init.WordLength   = UART_WORDLENGTH_8B;
    huart1.Init.StopBits     = UART_STOPBITS_1;
    huart1.Init.Parity       = UART_PARITY_NONE;
    huart1.Init.Mode         = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl    = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart1);
}

void debug_uart_send(const char *buf, uint16_t len) {
    HAL_UART_Transmit(&huart1, (const uint8_t *)buf, len, HAL_MAX_DELAY);
}
