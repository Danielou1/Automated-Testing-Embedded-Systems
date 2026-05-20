#ifndef STM32F4XX_HAL_GPIO_H
#define STM32F4XX_HAL_GPIO_H

#include <stdint.h>

typedef struct {
    volatile uint32_t dummy;
} GPIO_TypeDef;

typedef struct {
    uint32_t Pin;
    uint32_t Mode;
    uint32_t Pull;
    uint32_t Speed;
    uint32_t Alternate;
} GPIO_InitTypeDef;

extern GPIO_TypeDef mock_gpioa;
extern GPIO_TypeDef mock_gpiob;

#define GPIOA (&mock_gpioa)
#define GPIOB (&mock_gpiob)

#define GPIO_PIN_4 (1U << 4)
#define GPIO_PIN_5 (1U << 5)
#define GPIO_PIN_9 (1U << 9)
#define GPIO_PIN_10 (1U << 10)

#define GPIO_MODE_AF_PP 0x02U
#define GPIO_MODE_AF_OD 0x12U

#define GPIO_NOPULL 0x00U
#define GPIO_PULLUP 0x01U

#define GPIO_SPEED_FREQ_LOW 0x00U
#define GPIO_SPEED_FREQ_VERY_HIGH 0x03U

#define GPIO_AF1_TIM2 0x01U
#define GPIO_AF2_TIM3 0x02U
#define GPIO_AF7_USART1 0x07U

#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() ((void)0)

void HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init);

#endif
