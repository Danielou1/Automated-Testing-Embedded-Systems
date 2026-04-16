/**
 * @file system_clock.c
 * @brief System clock configuration — PLL setup and bus clock dividers.
 * @ingroup core
 */
#include "system_clock.h"
#include "stm32f4xx_hal.h"

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Enable Power Control clock and set voltage scaling for 180 MHz */
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    /* Enable HSE and configure PLL: HSE (8 MHz) -> PLL -> 180 MHz SYSCLK
     *
     * PLL_VCO = (HSE / PLLM) * PLLN = (8 MHz / 8) * 360 = 360 MHz
     * SYSCLK  = PLL_VCO / PLLP       = 360 MHz / 2      = 180 MHz
     * USB/RNG = PLL_VCO / PLLQ       = 360 MHz / 7      ~= 51.4 MHz
     */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState       = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState   = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource  = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM       = 8;
    RCC_OscInitStruct.PLL.PLLN       = 360;
    RCC_OscInitStruct.PLL.PLLP       = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ       = 7;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        /* Initialization error – hang here for debugger inspection */
        while (1) {
        }
    }

    /* Enable Over-Drive mode to reach 180 MHz */
    if (HAL_PWREx_EnableOverDrive() != HAL_OK) {
        while (1) {
        }
    }

    /* Configure bus clocks:
     *   HCLK  = SYSCLK / 1  = 180 MHz  (AHB)
     *   PCLK1 = HCLK   / 4  =  45 MHz  (APB1 – max 45 MHz)
     *   PCLK2 = HCLK   / 2  =  90 MHz  (APB2 – max 90 MHz)
     *
     * Flash latency: 5 wait states for 180 MHz at 3.3 V
     */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK) {
        while (1) {
        }
    }
}
