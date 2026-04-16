/**
 * @file can.c
 * @brief CAN1 peripheral initialisation — GPIO, bit timing, filter, and start.
 * @ingroup can
 */
#include "can.h"

CAN_HandleTypeDef g_hcan1;

bool can_peripheral_init(void) {
    __HAL_RCC_CAN1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* PA12 = CAN1_TX, PA11 = CAN1_RX (AF9)
     * BSP LCD claims these as LTDC R4/R5, so CAN init must run AFTER lcd_driver_init().
     * Only red colour bits are lost — display uses white-on-black text. */
    GPIO_InitTypeDef gpio = {0};
    gpio.Pin              = GPIO_PIN_11 | GPIO_PIN_12;
    gpio.Mode             = GPIO_MODE_AF_PP;
    gpio.Pull             = GPIO_NOPULL;
    gpio.Speed            = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate        = GPIO_AF9_CAN1;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* CAN1 configuration: 500 kbit/s on APB1 = 45 MHz
     * Bit time = Prescaler * (1 + BS1 + BS2) / APB1
     * 45 MHz / 5 = 9 MHz TQ clock
     * 1 + 15 + 2 = 18 TQ per bit
     * 9 MHz / 18 = 500 kbit/s */
    g_hcan1.Instance                  = CAN1;
    g_hcan1.Init.Prescaler            = 5;
    g_hcan1.Init.Mode                 = CAN_MODE_NORMAL;
    g_hcan1.Init.SyncJumpWidth        = CAN_SJW_1TQ;
    g_hcan1.Init.TimeSeg1             = CAN_BS1_15TQ;
    g_hcan1.Init.TimeSeg2             = CAN_BS2_2TQ;
    g_hcan1.Init.TimeTriggeredMode    = DISABLE;
    g_hcan1.Init.AutoBusOff           = ENABLE;
    g_hcan1.Init.AutoWakeUp           = DISABLE;
    g_hcan1.Init.AutoRetransmission   = ENABLE;
    g_hcan1.Init.ReceiveFifoLocked    = DISABLE;
    g_hcan1.Init.TransmitFifoPriority = DISABLE;

    if (HAL_CAN_Init(&g_hcan1) != HAL_OK) {
        return false;
    }

    /* Accept-all filter on bank 0 (CAN1 master banks start at 0) */
    CAN_FilterTypeDef filter    = {0};
    filter.FilterBank           = 0;
    filter.FilterMode           = CAN_FILTERMODE_IDMASK;
    filter.FilterScale          = CAN_FILTERSCALE_32BIT;
    filter.FilterIdHigh         = 0x0000;
    filter.FilterIdLow          = 0x0000;
    filter.FilterMaskIdHigh     = 0x0000;
    filter.FilterMaskIdLow      = 0x0000;
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterActivation     = ENABLE;
    filter.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(&g_hcan1, &filter) != HAL_OK) {
        return false;
    }

    if (HAL_CAN_Start(&g_hcan1) != HAL_OK) {
        return false;
    }

    return true;
}
