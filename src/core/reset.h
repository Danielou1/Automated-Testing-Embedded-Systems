/**
 * @file reset.h
 * @brief Reset reason detection and FAULT-triggered software reset.
 * @ingroup core
 */
#ifndef CORE_RESET_H
#define CORE_RESET_H

/**
 * @brief Reset reason detected at boot.
 */
typedef enum {
    RESET_REASON_POWER_ON = 0x00, /**< Power-on / brown-out reset */
    RESET_REASON_WATCHDOG = 0x01, /**< Independent watchdog (IWDG) fired */
    RESET_REASON_PIN      = 0x02, /**< External NRST pin reset */
    RESET_REASON_STANDBY  = 0x03, /**< Wakeup from STANDBY mode */
    RESET_REASON_FAULT    = 0x04, /**< NVIC_SystemReset after FAULT timeout */
    RESET_REASON_UNKNOWN  = 0x05, /**< Software reset without FAULT magic, or unclassified */
    RESET_REASON_WAKEUP   = 0x06, /**< STANDBY exit via WKUP pin (PA0 / USER button B1) */
} ResetReason_t;

/**
 * @brief Read RCC_CSR + PWR_CSR + RTC_BKP_DR0, classify the reset, clear all flags.
 *
 * Precedence: FAULT magic in BKP → STANDBY → WATCHDOG → software → PIN → POWER_ON.
 *
 * @return Detected ResetReason_t.
 *
 * @post RCC reset flags cleared, PWR SBF flag cleared, BKP magic cleared.
 */
ResetReason_t reset_reason_detect(void);

/**
 * @brief Trigger a FAULT software reset.
 *
 * Writes the FAULT magic into RTC_BKP_DR0 and calls NVIC_SystemReset().
 * Never returns.
 */
void reset_trigger_fault(void);

/**
 * @brief Human-readable name for a reset reason.
 *
 * @param reason  Reset reason to convert.
 * @return Pointer to a static string (e.g. "POWER_ON", "WATCHDOG").
 */
const char *reset_reason_name(ResetReason_t reason);

#endif /* CORE_RESET_H */
