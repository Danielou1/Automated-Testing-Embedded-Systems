/**
 * @file watchdog.c
 * @brief IWDG driver implementation — thin HAL wrapper.
 * @ingroup drivers
 */
#include "watchdog.h"

#include "stm32f4xx_hal.h"

static IWDG_HandleTypeDef hiwdg; /**< HAL handle for the independent watchdog (IWDG). */

bool watchdog_init(void) {
    hiwdg.Instance = IWDG;
    /* PR=/64, RLR=125 → 250 ms timeout at LSI=32 kHz. */
    hiwdg.Init.Prescaler = IWDG_PRESCALER_64;
    hiwdg.Init.Reload = 125U;
    return HAL_IWDG_Init(&hiwdg) == HAL_OK;
}

void watchdog_refresh(void) { (void) HAL_IWDG_Refresh(&hiwdg); }
