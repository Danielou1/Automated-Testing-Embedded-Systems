/**
 * @file state_machine.h
 * @brief System state machine — states and transitions.
 * @ingroup app
 *
 * @defgroup app Application Logic
 * @brief State machine, configuration, status tracking, and event logging.
 * @{
 */
#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief System states.
 */
typedef enum {
    SYS_STATE_BOOT        = 0x00, /**< Initial state after power-on or reset */
    SYS_STATE_SELFTEST    = 0x01, /**< Running peripheral self-tests */
    SYS_STATE_ACTIVE      = 0x02, /**< Normal operation — sensors read, CAN broadcasts active */
    SYS_STATE_MAINTENANCE = 0x03, /**< Authenticated maintenance — config writes allowed */
    SYS_STATE_SAFE        = 0x04, /**< Safety shutdown — broadcasts stopped, fan at fixed duty */
    SYS_STATE_STANDBY     = 0x05, /**< Low-power standby, wakeup via NRST */
    SYS_STATE_FAULT       = 0x06, /**< Unrecoverable fault — auto-reset after timeout */
} SystemState_t;

/** Timeout before NVIC_SystemReset in FAULT state (ms). */
#define FAULT_AUTO_RESET_TIMEOUT_MS 30000U

/**
 * @brief Initialise the state machine. Sets state to BOOT, logs the event.
 */
void state_machine_init(void);

/**
 * @brief Run one iteration of the state machine (called from task_state).
 */
void state_machine_run(void);

/**
 * @brief Get the current system state.
 *
 * @return Current SystemState_t value.
 */
SystemState_t state_machine_get_state(void);

/**
 * @brief Get a human-readable name for a state.
 *
 * @param state  State to convert.
 * @return Pointer to a static string (e.g. "ACTIVE", "FAULT").
 */
const char *state_machine_get_state_name(SystemState_t state);

/**
 * @brief Request a state transition from outside the state machine task.
 *
 * The transition is applied on the next state_machine_run() call.
 * Only specific transitions are allowed (ACTIVE ⇄ MAINTENANCE, ACTIVE →
 * STANDBY). Invalid requests are silently ignored.
 *
 * @param new_state  Requested target state.
 */
void state_machine_request_transition(SystemState_t new_state);

/**
 * @brief Clear the SAFE_STATE watchdog latch (host-triggered).
 *
 * No-op unless we are currently in SAFE_STATE. On success the next
 * `state_machine_run()` tick transitions SAFE → SELFTEST, which re-validates
 * peripherals before re-entering ACTIVE.
 */
void state_machine_clear_watchdog(void);

/**
 * @brief Seconds remaining until FAULT auto-reset.
 *
 * @return Ceiling-rounded seconds until NVIC_SystemReset fires, or 0 if the
 *         state machine is not currently in FAULT.
 */
uint8_t state_machine_get_fault_countdown_s(void);

#endif /* STATE_MACHINE_H */
/** @} */
