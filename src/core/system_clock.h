/**
 * @file system_clock.h
 * @brief System clock configuration — HSE + PLL to 180 MHz.
 * @ingroup core
 */
#ifndef SYSTEM_CLOCK_H
#define SYSTEM_CLOCK_H

/**
 * @brief Configure the system clock to 180 MHz using HSE (8 MHz) through PLL.
 *
 *   SYSCLK = 180 MHz,
 *   AHB    = 180 MHz,
 *   APB1   =  45 MHz  (max for APB1 peripherals, e.g. CAN),
 *   APB2   =  90 MHz,
 *   Flash  =  5 wait states (required at 180 MHz / 3.3 V).
 *
 * @warning Hangs in an infinite loop on HAL_RCC_OscConfig or HAL_PWREx_EnableOverDrive
 *          failure — intended for debugger inspection.
 */
void SystemClock_Config(void);

#endif /* SYSTEM_CLOCK_H */
