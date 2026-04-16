/**
 * @file watchdog.h
 * @brief Independent watchdog (IWDG) driver — init and refresh.
 * @ingroup drivers
 */
#ifndef DRIVER_WATCHDOG_H
#define DRIVER_WATCHDOG_H

#include <stdbool.h>

/**
 * @brief Nominal IWDG timeout in milliseconds.
 *
 * Prescaler /32 + reload 250 at LSI 32 kHz gives ~250 ms nominal. LSI spread
 * of roughly ±40% means the real-world range is ~170–470 ms.
 */
#define WATCHDOG_TIMEOUT_MS 250U

/**
 * @brief Initialise and start the IWDG.
 *
 * @retval true  HAL_IWDG_Init() succeeded.
 * @retval false HAL reported an error.
 *
 * @note Once started, the IWDG cannot be stopped except by a chip reset.
 */
bool watchdog_init(void);

/**
 * @brief Refresh the IWDG counter.
 *
 * Called from task_watchdog every 100 ms and from main() between peripheral
 * init steps during boot.
 *
 * @note Safe from any task context — writes a single register.
 */
void watchdog_refresh(void);

#endif /* DRIVER_WATCHDOG_H */
