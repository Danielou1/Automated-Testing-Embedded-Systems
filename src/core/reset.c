/**
 * @file reset.c
 * @brief Reset reason detection and FAULT-triggered software reset.
 * @ingroup core
 *
 * Backup register RTC_BKP_DR0 is used as a one-shot flag: `reset_trigger_fault`
 * writes FAULT_MAGIC before calling NVIC_SystemReset, and the next boot reads
 * + clears it in `reset_reason_detect`. Backup domain access requires PWR
 * clock + DBP bit set.
 */
#include "reset.h"

#include "stm32f4xx_hal.h"

#include <stdbool.h>
#include <stdint.h>

/** Magic value stored in `RTC_BKP_DR0` to flag a forced FAULT reset across `NVIC_SystemReset()`. */
#define FAULT_MAGIC 0xFA1C0DE5U

/**
 * @brief Enable PWR clock and unlock the backup domain so RTC_BKP_DRx are writable.
 */
static void backup_access_enable(void) {
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();
}

/**
 * @brief Read the FAULT-magic backup register (RTC_BKP_DR0).
 *
 * @return Current value of RTC_BKP_DR0.
 */
static uint32_t backup_read(void) { return RTC->BKP0R; }

/**
 * @brief Write the FAULT-magic backup register (RTC_BKP_DR0).
 *
 * @param value  Word to store — `FAULT_MAGIC` to flag a forced reset, 0 to clear.
 */
static void backup_write(uint32_t value) { RTC->BKP0R = value; }

ResetReason_t reset_reason_detect(void) {
    backup_access_enable();

    const uint32_t csr = RCC->CSR;
    const bool iwdg_flag = (csr & RCC_CSR_IWDGRSTF) != 0U;
    const bool pin_flag = (csr & RCC_CSR_PINRSTF) != 0U;
    const bool por_flag = (csr & RCC_CSR_PORRSTF) != 0U;
    const bool bor_flag = (csr & RCC_CSR_BORRSTF) != 0U;
    const bool sft_flag = (csr & RCC_CSR_SFTRSTF) != 0U;
    const bool sb_flag = (PWR->CSR & PWR_CSR_SBF) != 0U;
    const bool wu_flag = (PWR->CSR & PWR_CSR_WUF) != 0U;
    const uint32_t bkp_magic = backup_read();

    /* Two distinct shapes both resolve to PIN — fold them so they can share a
     * single branch (avoids bugprone-branch-clone) without disturbing the rest
     * of the precedence chain.
     *
     *   - nrst_during_standby: SBF set, neither IWDG nor WU → NRST press while
     *     in STANDBY. PINRSTF alone is not a clean discriminator on STM32F4
     *     (asserted on nearly every reset via the internal reset network), so
     *     SBF is what identifies this case.
     *   - cold_nrst: PINRSTF asserted on a non-standby boot, with POR/BOR
     *     absent so it is not a power-up. The extra !iwdg/!sft guards keep the
     *     original precedence: if IWDG or SFT also fired, those arms still win
     *     below. */
    const bool nrst_during_standby = sb_flag && !iwdg_flag && !wu_flag;
    const bool cold_nrst = pin_flag && !por_flag && !bor_flag && !sb_flag && !iwdg_flag && !sft_flag;

    ResetReason_t reason;
    if (bkp_magic == FAULT_MAGIC) {
        reason = RESET_REASON_FAULT;
    } else if (sb_flag && iwdg_flag) {
        /* IWDG fired during STANDBY (F429 cannot freeze IWDG in standby).
         * main() re-enters STANDBY before IWDG restarts, keeping the chip
         * dormant until the user presses NRST. */
        reason = RESET_REASON_STANDBY;
    } else if (sb_flag && wu_flag) {
        /* SBF + WUF: STANDBY exit via WKUP1 pin (PA0 / USER button B1).
         * RM0090 says "WUF is cleared by a system reset" — empirically on
         * F429 it survives the wake-caused reset long enough to be read
         * here. If a future TB adds RTC wake, WUF will also assert on that
         * path and this arm must be extended. */
        reason = RESET_REASON_WAKEUP;
    } else if (nrst_during_standby || cold_nrst) {
        reason = RESET_REASON_PIN;
    } else if (iwdg_flag) {
        reason = RESET_REASON_WATCHDOG;
    } else if (sft_flag) {
        reason = RESET_REASON_UNKNOWN;
    } else {
        reason = RESET_REASON_POWER_ON;
    }

    backup_write(0U);
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);
    __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
    __HAL_RCC_CLEAR_RESET_FLAGS();

    return reason;
}

void reset_trigger_fault(void) {
    backup_access_enable();
    backup_write(FAULT_MAGIC);
    __DSB();
    NVIC_SystemReset();
    for (;;) {
    }
}

const char *reset_reason_name(ResetReason_t reason) {
    switch (reason) {
    case RESET_REASON_POWER_ON:
        return "POWER_ON";
    case RESET_REASON_WATCHDOG:
        return "WATCHDOG";
    case RESET_REASON_PIN:
        return "PIN";
    case RESET_REASON_STANDBY:
        return "STANDBY";
    case RESET_REASON_WAKEUP:
        return "WAKEUP";
    case RESET_REASON_FAULT:
        return "FAULT";
    case RESET_REASON_UNKNOWN:
    default:
        return "UNKNOWN";
    }
}
