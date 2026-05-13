#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H

#include <stdint.h>

typedef struct {
    volatile uint32_t dummy;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t dummy;
} USART_TypeDef;

typedef enum {
    HAL_OK = 0,
    HAL_ERROR = 1,
} HAL_StatusTypeDef;

typedef struct {
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
    uint32_t Alternate;
} GPIO_InitTypeDef;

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

extern GPIO_TypeDef mock_gpioa;
extern USART_TypeDef mock_usart1;

#define GPIOA (&mock_gpioa)
#define USART1 (&mock_usart1)

#define GPIO_PIN_9 (1U << 9)
#define GPIO_PIN_10 (1U << 10)
#define GPIO_MODE_AF_PP 0x02U
#define GPIO_PULLUP 0x01U
#define GPIO_SPEED_FREQ_VERY_HIGH 0x03U
#define GPIO_AF7_USART1 0x07U

#define UART_WORDLENGTH_8B 0x00U
#define UART_STOPBITS_1 0x00U
#define UART_PARITY_NONE 0x00U
#define UART_MODE_TX_RX 0x03U
#define UART_HWCONTROL_NONE 0x00U
#define UART_OVERSAMPLING_16 0x00U

#define HAL_MAX_DELAY 0xffffffffU

#define __HAL_RCC_USART1_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)

void HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init);
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                    uint32_t timeout);

#endif
