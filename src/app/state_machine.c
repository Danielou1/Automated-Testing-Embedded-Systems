/**
 * @file state_machine.c
 * @brief State machine implementation — BOOT/SELFTEST/ACTIVE/SAFE/MAINTENANCE/FAULT/STANDBY transitions.
 * @ingroup app
 *
 * `g_status.system.state` and `g_status.system.uptime_s` are `volatile`
 * atomic scalars. The `bme280.sensor_ok` / `gyro.sensor_ok` booleans read in
 * SELFTEST are likewise atomic. The fan section mutex is taken briefly when
 * dropping PID on SAFE entry.
 *
 * SAFE_STATE has a single entry trigger (watchdog-reset-at-boot) and a single
 * exit path (`CMD_CLEAR_WATCHDOG` → SELFTEST → ACTIVE or FAULT).
 */
#include "state_machine.h"

#include "FreeRTOS.h"
#include "can_tx.h"
#include "config.h"
#include "debug.h"
#include "fan.h"
#include "log.h"
#include "reset.h"
#include "status.h"
#include "stm32f4xx_hal.h"
#include "task.h"

/** @name Log event codes for state transitions */
/** @{ */
#define LOG_CODE_STATE_BOOT 0x0001U             /**< Logged on entry to BOOT (first boot or after reset) */
#define LOG_CODE_STATE_SELFTEST 0x0002U         /**< Logged on entry to SELFTEST */
#define LOG_CODE_STATE_ACTIVE 0x0003U           /**< Logged on entry to ACTIVE */
#define LOG_CODE_STATE_MAINTENANCE 0x0004U      /**< Logged on MAINTENANCE entry */
#define LOG_CODE_STATE_MAINTENANCE_EXIT 0x0005U /**< Logged on MAINTENANCE exit back to ACTIVE */
#define LOG_CODE_STATE_FAULT 0x0006U            /**< Logged on entry to FAULT (peripheral self-test failed) */
#define LOG_CODE_STATE_SAFE 0x0009U             /**< Logged on entry to SAFE_STATE */
/** @} */

static SystemState_t current_state = SYS_STATE_BOOT;   /**< State currently being executed by `state_machine_run()`. */
static SystemState_t requested_state = SYS_STATE_BOOT; /**< Target state for a pending host-requested transition. */
static bool transition_pending = false;                /**< true while `requested_state` is waiting to be applied. */
static TickType_t fault_entry_tick =
    0; /**< `xTaskGetTickCount()` snapshot taken on FAULT entry — drives the 30 s auto-reset countdown. */

/** SAFE_STATE clear latch — set by `state_machine_clear_watchdog()` and
 *  consumed on the next SAFE tick to drive SAFE → SELFTEST. */
static bool watchdog_cleared;

/**
 * @brief Transition to a new state, log the event, and print to UART.
 *
 * @param new_state  Target state.
 * @param log_code   Log event code for the transition.
 */
static void transition_to(SystemState_t new_state, uint32_t log_code) {
    current_state = new_state;
    g_status.system.state = new_state;
    if (new_state == SYS_STATE_FAULT) {
        fault_entry_tick = xTaskGetTickCount();
    }
    log_write(LOG_LEVEL_INFO, LOG_SOURCE_SYSTEM, log_code);
    debug_printf("[STATE] %s", state_machine_get_state_name(new_state));
}

/**
 * @brief Execute SAFE_STATE entry actions.
 *
 * 1. Transition to SYS_STATE_SAFE — also logs INFO STATE + UART line.
 * 2. Log ERROR (watchdog reset).
 * 3. Flush dirty config to flash.
 * 4. Drop PID, set fan to safe duty, update fan status.
 * 5. One-shot 0x106 broadcast (payload all zero).
 */
static void enter_safe_state(void) {
    transition_to(SYS_STATE_SAFE, LOG_CODE_STATE_SAFE);
    log_write(LOG_LEVEL_ERROR, LOG_SOURCE_SYSTEM, LOG_CODE_SAFE_WATCHDOG_RESET);
    debug_printf("[SAFE] watchdog reset");

    if (config_check_and_clear_dirty()) {
        config_save_to_flash();
    }

    uint8_t safe_duty = g_config.fan.safe_state_duty_cycle;
    fan.set_duty((float) safe_duty);
    xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
    g_status.fan.current_duty_cycle = safe_duty;
    g_status.fan.pid_active = false;
    xSemaphoreGive(g_status_fan_mutex);

    can_tx_broadcast_safe_state();
    debug_printf("[CAN] safe_state tx");

    watchdog_cleared = false;
}

void state_machine_init(void) {
    current_state = SYS_STATE_BOOT;
    g_status.system.state = SYS_STATE_BOOT;
    log_write(LOG_LEVEL_INFO, LOG_SOURCE_SYSTEM, LOG_CODE_STATE_BOOT);
    debug_printf("[STATE] BOOT");
}

// NOLINTNEXTLINE(readability-function-cognitive-complexity)
void state_machine_run(void) {
    switch (current_state) {
    case SYS_STATE_BOOT:
        /* Skip SELFTEST if the previous reset was watchdog — the condition
         * that caused it (likely a runaway task) has not been diagnosed, so
         * we park in SAFE until the host clears the latch. */
        if (g_status.system.last_reset_reason == RESET_REASON_WATCHDOG) {
            enter_safe_state();
        } else {
            transition_to(SYS_STATE_SELFTEST, LOG_CODE_STATE_SELFTEST);
        }
        break;

    case SYS_STATE_SELFTEST:
        if (!g_status.bme280.sensor_ok || !g_status.gyro.sensor_ok) {
            if (!g_status.bme280.sensor_ok) {
                log_write(LOG_LEVEL_FATAL, LOG_SOURCE_BME280, LOG_CODE_SELFTEST_FAIL);
            }
            if (!g_status.gyro.sensor_ok) {
                log_write(LOG_LEVEL_FATAL, LOG_SOURCE_GYRO, LOG_CODE_SELFTEST_FAIL);
            }
            transition_to(SYS_STATE_FAULT, LOG_CODE_STATE_FAULT);
            break;
        }
        transition_to(SYS_STATE_ACTIVE, LOG_CODE_STATE_ACTIVE);
        break;

    case SYS_STATE_ACTIVE:
        g_status.system.uptime_s = xTaskGetTickCount() / configTICK_RATE_HZ;

        if (transition_pending && requested_state == SYS_STATE_MAINTENANCE) {
            transition_pending = false;
            transition_to(SYS_STATE_MAINTENANCE, LOG_CODE_STATE_MAINTENANCE);
        } else if (transition_pending && requested_state == SYS_STATE_STANDBY) {
            transition_pending = false;
            transition_to(SYS_STATE_STANDBY, LOG_CODE_STANDBY_ENTRY);
        }
        break;

    case SYS_STATE_SAFE:
        g_status.system.uptime_s = xTaskGetTickCount() / configTICK_RATE_HZ;

        if (watchdog_cleared) {
            log_write(LOG_LEVEL_INFO, LOG_SOURCE_SYSTEM, LOG_CODE_SAFE_RESOLVED);
            debug_printf("[SAFE] cleared");
            watchdog_cleared = false;
            transition_to(SYS_STATE_SELFTEST, LOG_CODE_STATE_SELFTEST);
        }
        break;

    case SYS_STATE_MAINTENANCE:
        g_status.system.uptime_s = xTaskGetTickCount() / configTICK_RATE_HZ;

        if (transition_pending && requested_state == SYS_STATE_ACTIVE) {
            transition_pending = false;
            transition_to(SYS_STATE_ACTIVE, LOG_CODE_STATE_MAINTENANCE_EXIT);
        }
        break;

    case SYS_STATE_FAULT: {
        TickType_t elapsed = xTaskGetTickCount() - fault_entry_tick;
        if (elapsed >= pdMS_TO_TICKS(FAULT_AUTO_RESET_TIMEOUT_MS)) {
            debug_printf("[FAULT] resetting now");
            reset_trigger_fault();
        }
        break;
    }

    case SYS_STATE_STANDBY:
        /* Entry-only by construction: HAL_PWR_EnterSTANDBYMode() never
         * returns, so this case runs exactly once after the transition.
         * The 1 s delay lets task_lcd pick up the STANDBY state and render
         * the splash before the chip powers down. */
        if (config_check_and_clear_dirty()) {
            config_save_to_flash();
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        /* Arm WKUP1 (PA0 / USER button B1) as the user-facing wake source.
         * NRST remains available as a hard reset. IWDG still runs and will
         * reset the chip ~250 ms in — main() catches that via SBF+IWDG and
         * re-enters STANDBY silently before restarting IWDG. */
        HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
        debug_printf("[STATE] STANDBY: entering low-power mode");
        HAL_PWR_EnterSTANDBYMode();
        break;

    default:
        break;
    }
}

SystemState_t state_machine_get_state(void) { return current_state; }

void state_machine_request_transition(SystemState_t new_state) {
    const bool valid = (current_state == SYS_STATE_ACTIVE && new_state == SYS_STATE_MAINTENANCE) ||
                       (current_state == SYS_STATE_MAINTENANCE && new_state == SYS_STATE_ACTIVE) ||
                       (current_state == SYS_STATE_ACTIVE && new_state == SYS_STATE_STANDBY);
    if (valid) {
        requested_state = new_state;
        transition_pending = true;
    }
}

void state_machine_clear_watchdog(void) {
    if (current_state != SYS_STATE_SAFE) {
        return;
    }
    watchdog_cleared = true;
}

uint8_t state_machine_get_fault_countdown_s(void) {
    if (current_state != SYS_STATE_FAULT) {
        return 0U;
    }
    TickType_t elapsed_ticks = xTaskGetTickCount() - fault_entry_tick;
    uint32_t elapsed_ms = (uint32_t) elapsed_ticks * 1000U / configTICK_RATE_HZ;
    if (elapsed_ms >= FAULT_AUTO_RESET_TIMEOUT_MS) {
        return 0U;
    }
    uint32_t remaining_ms = FAULT_AUTO_RESET_TIMEOUT_MS - elapsed_ms;
    return (uint8_t) ((remaining_ms + 999U) / 1000U);
}

const char *state_machine_get_state_name(SystemState_t state) {
    switch (state) {
    case SYS_STATE_BOOT:
        return "BOOT";
    case SYS_STATE_SELFTEST:
        return "SELFTEST";
    case SYS_STATE_ACTIVE:
        return "ACTIVE";
    case SYS_STATE_MAINTENANCE:
        return "MAINTENANCE";
    case SYS_STATE_SAFE:
        return "SAFE_STATE";
    case SYS_STATE_STANDBY:
        return "STANDBY";
    case SYS_STATE_FAULT:
        return "FAULT";
    default:
        return "UNKNOWN";
    }
}
