/**
 * @file flash.c
 * @brief Flash storage driver — HAL-based sector erase and word-aligned write.
 * @ingroup drivers
 *
 * Uses the STM32 HAL flash API. The STM32F429 operates at 3.3 V, so
 * FLASH_VOLTAGE_RANGE_3 (word programming) is used.
 */
#include "flash.h"
#include "debug.h"
#include "stm32f4xx_hal.h"

/**
 * @brief Erase a single flash sector.
 *
 * @param sector  Sector number (0–23 on STM32F429).
 *
 * @retval true  Erase completed successfully.
 * @retval false HAL reported an error.
 */
static bool flash_erase_sector(uint8_t sector) {
    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef erase = {
        .TypeErase    = FLASH_TYPEERASE_SECTORS,
        .Banks        = (sector >= 12U) ? FLASH_BANK_2 : FLASH_BANK_1,
        .Sector       = sector,
        .NbSectors    = 1,
        .VoltageRange = FLASH_VOLTAGE_RANGE_3,
    };

    uint32_t          sector_error = 0;
    HAL_StatusTypeDef rc           = HAL_FLASHEx_Erase(&erase, &sector_error);

    HAL_FLASH_Lock();
    return (rc == HAL_OK);
}

/**
 * @brief Write data to flash, word-aligned.
 *
 * @param address  Destination flash address (must be 4-byte aligned).
 * @param data     Source data buffer.
 * @param size     Number of bytes to write (rounded up to 4-byte boundary).
 *
 * @retval true  All words written successfully.
 * @retval false HAL reported an error on at least one word.
 *
 * @pre The destination sector must be erased before writing.
 */
static bool flash_write(uint32_t address, const void *data, uint32_t size) {
    HAL_FLASH_Unlock();

    const uint8_t *src   = (const uint8_t *)data;
    uint32_t       words = (size + 3U) / 4U;
    bool           ok    = true;

    for (uint32_t i = 0; i < words; i++) {
        uint32_t word = 0;
        /* Copy up to 4 bytes, padding trailing bytes with 0xFF */
        for (uint32_t b = 0; b < 4U; b++) {
            uint32_t offset = i * 4U + b;
            if (offset < size) {
                word |= (uint32_t)src[offset] << (b * 8U);
            } else {
                word |= 0xFFU << (b * 8U);
            }
        }

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, address + i * 4U, word) != HAL_OK) {
            ok = false;
            break;
        }
    }

    HAL_FLASH_Lock();
    return ok;
}

FlashInterface_t flash_driver = {
    .erase_sector = flash_erase_sector,
    .write        = flash_write,
};
