/**
 * @file can.h
 * @brief CAN1 peripheral initialisation — GPIO, bit timing, and filter setup.
 * @ingroup can
 */
#ifndef CAN_H
#define CAN_H

#include "stm32f4xx_hal.h"

#include <stdbool.h>

/** Global CAN1 handle, shared by TX and RX modules. */
extern CAN_HandleTypeDef g_hcan1;

/**
 * @brief Initialise CAN1 peripheral (GPIO PA11/PA12, 500 kbit/s, accept-all filter, start).
 *
 * @pre lcd_driver_init() has been called — PA11/PA12 are shared with BSP LTDC
 *      (R4/R5) and must be reclaimed after LCD init.
 *
 * @retval true  CAN1 started successfully.
 * @retval false HAL_CAN_Init, filter config, or CAN start failed.
 */
bool can_peripheral_init(void);

#endif /* CAN_H */
