#ifndef STM32F4XX_HAL_UART_H
#define STM32F4XX_HAL_UART_H

#include <stdint.h>

#include "stm32f4xx_hal_def.h"

typedef struct {
    volatile uint32_t dummy;
} USART_TypeDef;

typedef struct {
    uint32_t BaudRate;
    uint32_t WordLength;
    uint32_t StopBits;
    uint32_t Parity;
    uint32_t Mode;
    uint32_t HwFlowCtl;
    uint32_t OverSampling;
} UART_InitTypeDef;

typedef struct {
    USART_TypeDef *Instance;
    UART_InitTypeDef Init;
} UART_HandleTypeDef;

extern USART_TypeDef mock_usart1;

#define USART1 (&mock_usart1)

#define UART_WORDLENGTH_8B 0x00U
#define UART_STOPBITS_1 0x00U
#define UART_PARITY_NONE 0x00U
#define UART_MODE_TX_RX 0x03U
#define UART_HWCONTROL_NONE 0x00U
#define UART_OVERSAMPLING_16 0x00U

#define __HAL_RCC_USART1_CLK_ENABLE() ((void)0)

HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                    uint32_t timeout);

#endif
