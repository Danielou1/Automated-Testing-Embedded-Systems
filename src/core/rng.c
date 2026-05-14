/**
 * @file rng.c
 * @brief Hardware RNG — HAL wrapper for random number generation.
 * @ingroup core
 */
#include "rng.h"

#include "stm32f4xx_hal.h"

static RNG_HandleTypeDef hrng; /**< HAL handle for the on-chip hardware RNG. */

/**
 * @brief RNG MSP init — enables the RNG clock on AHB2.
 *
 * @param hrng_param  RNG handle (unused, single instance).
 */
void HAL_RNG_MspInit(RNG_HandleTypeDef *hrng_param) {
    (void) hrng_param;
    __HAL_RCC_RNG_CLK_ENABLE();
}

bool rng_init(void) {
    hrng.Instance = RNG;
    return (HAL_RNG_Init(&hrng) == HAL_OK);
}

bool rng_generate(uint32_t *out) { return (HAL_RNG_GenerateRandomNumber(&hrng, out) == HAL_OK); }
