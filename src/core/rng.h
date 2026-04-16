/**
 * @file rng.h
 * @brief Hardware RNG peripheral — init and random number generation.
 * @ingroup core
 */
#ifndef RNG_H
#define RNG_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Initialise the hardware RNG peripheral.
 *
 * Enables the RNG clock (AHB2) and configures the peripheral.
 *
 * @retval true  RNG initialised successfully.
 * @retval false HAL_RNG_Init() failed.
 */
bool rng_init(void);

/**
 * @brief Generate a 32-bit random number.
 *
 * @param[out] out  Pointer to store the generated value.
 *
 * @retval true  Random number generated successfully.
 * @retval false RNG generation failed.
 *
 * @pre rng_init() has been called.
 */
bool rng_generate(uint32_t *out);

#endif /* RNG_H */
