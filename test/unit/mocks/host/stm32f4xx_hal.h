#ifndef STM32F4XX_HAL_H
#define STM32F4XX_HAL_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    volatile uint32_t dummy;
} GPIO_TypeDef;

typedef struct {
    volatile uint32_t dummy;
} USART_TypeDef;

typedef struct {
    volatile uint32_t dummy;
} TIM_TypeDef;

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

typedef struct {
    uint32_t Prescaler;
    uint32_t CounterMode;
    uint32_t Period;
    uint32_t ClockDivision;
    uint32_t RepetitionCounter;
    uint32_t AutoReloadPreload;
} TIM_Base_InitTypeDef;

typedef struct {
    TIM_TypeDef *Instance;
    TIM_Base_InitTypeDef Init;
    uint32_t Channel;
} TIM_HandleTypeDef;

typedef struct {
    uint32_t OCMode;
    uint32_t Pulse;
    uint32_t OCPolarity;
    uint32_t OCNPolarity;
    uint32_t OCFastMode;
    uint32_t OCIdleState;
    uint32_t OCNIdleState;
} TIM_OC_InitTypeDef;

typedef struct {
    uint32_t ICPolarity;
    uint32_t ICSelection;
    uint32_t ICPrescaler;
    uint32_t ICFilter;
} TIM_IC_InitTypeDef;

extern GPIO_TypeDef mock_gpioa;
extern GPIO_TypeDef mock_gpiob;
extern USART_TypeDef mock_usart1;
extern TIM_TypeDef mock_tim2;
extern TIM_TypeDef mock_tim3;

#define GPIOA (&mock_gpioa)
#define GPIOB (&mock_gpiob)
#define USART1 (&mock_usart1)
#define TIM2 (&mock_tim2)
#define TIM3 (&mock_tim3)

#define GPIO_PIN_4 (1U << 4)
#define GPIO_PIN_5 (1U << 5)
#define GPIO_PIN_9 (1U << 9)
#define GPIO_PIN_10 (1U << 10)
#define GPIO_MODE_AF_PP 0x02U
#define GPIO_MODE_AF_OD 0x12U
#define GPIO_PULLUP 0x01U
#define GPIO_NOPULL 0x00U
#define GPIO_SPEED_FREQ_LOW 0x00U
#define GPIO_SPEED_FREQ_VERY_HIGH 0x03U
#define GPIO_AF1_TIM2 0x01U
#define GPIO_AF2_TIM3 0x02U
#define GPIO_AF7_USART1 0x07U

#define UART_WORDLENGTH_8B 0x00U
#define UART_STOPBITS_1 0x00U
#define UART_PARITY_NONE 0x00U
#define UART_MODE_TX_RX 0x03U
#define UART_HWCONTROL_NONE 0x00U
#define UART_OVERSAMPLING_16 0x00U

#define TIM_CHANNEL_1 0x00000000U
#define TIM_COUNTERMODE_UP 0x00000000U
#define TIM_CLOCKDIVISION_DIV1 0x00000000U
#define TIM_AUTORELOAD_PRELOAD_ENABLE 0x00000080U
#define TIM_AUTORELOAD_PRELOAD_DISABLE 0x00000000U
#define TIM_OCMODE_PWM1 0x00000060U
#define TIM_OCPOLARITY_HIGH 0x00000000U
#define TIM_OCFAST_DISABLE 0x00000000U
#define TIM_ICPOLARITY_RISING 0x00000000U
#define TIM_ICSELECTION_DIRECTTI 0x00000001U
#define TIM_ICPSC_DIV1 0x00000000U

#define TIM2_IRQn 28

#define HAL_TIM_ACTIVE_CHANNEL_1 0x01U
#define HAL_MAX_DELAY 0xffffffffU

#define __HAL_RCC_USART1_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOA_CLK_ENABLE() ((void)0)
#define __HAL_RCC_GPIOB_CLK_ENABLE() ((void)0)
#define __HAL_RCC_TIM2_CLK_ENABLE() ((void)0)
#define __HAL_RCC_TIM3_CLK_ENABLE() ((void)0)

#define __HAL_TIM_SET_COMPARE(__HANDLE__, __CHANNEL__, __COMPARE__) \
    hal_mock_set_compare(__HANDLE__, __CHANNEL__, __COMPARE__)

void hal_mock_set_compare(TIM_HandleTypeDef *htim, uint32_t channel, uint32_t compare);

void HAL_GPIO_Init(GPIO_TypeDef *GPIOx, GPIO_InitTypeDef *GPIO_Init);
HAL_StatusTypeDef HAL_UART_Init(UART_HandleTypeDef *huart);
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart, const uint8_t *data, uint16_t len,
                                    uint32_t timeout);

HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *htim, TIM_OC_InitTypeDef *sConfig, uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_PWM_Start(TIM_HandleTypeDef *htim, uint32_t Channel);

HAL_StatusTypeDef HAL_TIM_IC_Init(TIM_HandleTypeDef *htim);
HAL_StatusTypeDef HAL_TIM_IC_ConfigChannel(TIM_HandleTypeDef *htim, TIM_IC_InitTypeDef *sConfig, uint32_t Channel);
HAL_StatusTypeDef HAL_TIM_IC_Start_IT(TIM_HandleTypeDef *htim, uint32_t Channel);

void HAL_TIM_IRQHandler(TIM_HandleTypeDef *htim);
uint32_t HAL_TIM_ReadCapturedValue(TIM_HandleTypeDef *htim, uint32_t Channel);

uint32_t HAL_GetTick(void);

void HAL_NVIC_SetPriority(int IRQn, uint32_t PreemptPriority, uint32_t SubPriority);
void HAL_NVIC_EnableIRQ(int IRQn);

#endif
