/**
 * @file flash.h
 * @brief Flash storage driver interface — sector erase and word-aligned write.
 * @ingroup drivers
 */
#ifndef FLASH_H
#define FLASH_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Flash driver interface for testability.
 */
typedef struct {
    bool (*erase_sector)(uint8_t sector);                             /**< Erase a flash sector */
    bool (*write)(uint32_t address, const void *data, uint32_t size); /**< Write data to flash (word-aligned) */
} FlashInterface_t;

/** Global flash driver instance. */
extern FlashInterface_t flash_driver;

#endif /* FLASH_H */
