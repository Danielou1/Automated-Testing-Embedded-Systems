/**
 * @file can_rx.c
 * @brief CAN RX command handler — dispatches status, config, and log queries.
 * @ingroup can
 */
#include "can_rx.h"

#include "can.h"
#include "can_protocol.h"
#include "config.h"
#include "debug.h"
#include "log.h"
#include "rng.h"
#include "state_machine.h"
#include "status.h"

#include <string.h>

static TaskHandle_t rx_task;

/** @name Maintenance challenge state */
/** @{ */
static uint32_t maint_challenge;       /**< Current challenge value */
static bool     maint_challenge_valid; /**< true if a challenge is pending */
static uint32_t maint_challenge_tick;  /**< Tick count when challenge was issued */
/** @} */

/* ---- Response helpers --------------------------------------------------- */

/**
 * @brief Send a CAN response frame.
 *
 * @param id       Standard CAN frame ID.
 * @param payload  Payload buffer (up to 8 bytes).
 * @param dlc      Data length code.
 */
static void send_response(uint32_t id, const uint8_t *payload, uint8_t dlc) {
    CAN_TxHeaderTypeDef header = {0};
    header.StdId               = id;
    header.IDE                 = CAN_ID_STD;
    header.RTR                 = CAN_RTR_DATA;
    header.DLC                 = dlc;
    header.TransmitGlobalTime  = DISABLE;

    uint32_t mailbox;
    HAL_CAN_AddTxMessage(&g_hcan1, &header, (uint8_t *)payload, &mailbox);
}

/* ---- Status query handler ----------------------------------------------- */

/**
 * @brief Handle CMD_READ_STATUS — read status_id from byte 0, respond with data.
 *
 * @param rx_data  Received frame payload.
 * @param dlc      Received frame DLC.
 */
static void handle_read_status(const uint8_t *rx_data, uint8_t dlc) {
    if (dlc < 1) {
        return;
    }

    uint8_t status_id = rx_data[0];
    uint8_t resp[8]   = {0};
    resp[0]           = status_id;

    debug_printf("[CAN] rx status_id=0x%02x", status_id);

    /* Per status.h @ref status_locking: system.* and log.entry_count are
     * atomic scalars read lock-free. Grouped sections take their section
     * mutex for the duration of the coherent read. */
    switch ((StatusId_t)status_id) {
    case STATUS_ID_SYSTEM_STATE:
        resp[1] = (uint8_t)g_status.system.state;
        break;
    case STATUS_ID_LAST_RESET_REASON:
        resp[1] = (uint8_t)g_status.system.last_reset_reason;
        break;
    case STATUS_ID_CONFIG_SOURCE:
        resp[1] = (uint8_t)g_status.system.config_source;
        break;
    case STATUS_ID_UPTIME: {
        uint32_t uptime = g_status.system.uptime_s;
        memcpy(&resp[1], &uptime, sizeof(uint32_t));
        break;
    }
    case STATUS_ID_BME280:
        xSemaphoreTake(g_status_bme280_mutex, portMAX_DELAY);
        resp[1] = g_status.bme280.sensor_ok ? 1U : 0U;
        memcpy(&resp[2], &g_status.bme280.last_temp, sizeof(float));
        resp[6] = g_status.bme280.threshold_exceeded;
        xSemaphoreGive(g_status_bme280_mutex);
        break;
    case STATUS_ID_GYRO:
        xSemaphoreTake(g_status_gyro_mutex, portMAX_DELAY);
        resp[1] = g_status.gyro.sensor_ok ? 1U : 0U;
        resp[3] = g_status.gyro.shock_detected ? 1U : 0U;
        xSemaphoreGive(g_status_gyro_mutex);
        break;
    case STATUS_ID_FAN:
        xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
        memcpy(&resp[1], &g_status.fan.current_rpm, sizeof(uint16_t));
        resp[3] = g_status.fan.current_duty_cycle;
        resp[5] = g_status.fan.pid_active ? 1U : 0U;
        xSemaphoreGive(g_status_fan_mutex);
        break;
    case STATUS_ID_FLASH:
        xSemaphoreTake(g_status_flash_mutex, portMAX_DELAY);
        memcpy(&resp[1], &g_status.flash.write_cycles, sizeof(uint32_t));
        resp[5] = g_status.flash.last_write_ok ? 1U : 0U;
        xSemaphoreGive(g_status_flash_mutex);
        break;
    case STATUS_ID_LOG: {
        uint16_t count = g_status.log.entry_count;
        memcpy(&resp[1], &count, sizeof(uint16_t));
        break;
    }
    default:
        return;
    }

    send_response(CAN_ID_RESP_STATUS, resp, 8);
}

/* ---- Config query handler ----------------------------------------------- */

/**
 * @brief Handle CMD_READ_CONFIG — read config_id from byte 0, respond with value.
 *
 * @param rx_data  Received frame payload.
 * @param dlc      Received frame DLC.
 */
static void handle_read_config(const uint8_t *rx_data, uint8_t dlc) {
    if (dlc < 1) {
        return;
    }

    uint8_t config_id = rx_data[0];
    uint8_t resp[8]   = {0};
    resp[0]           = config_id;

    debug_printf("[CAN] rx config_id=0x%02x", config_id);

    xSemaphoreTake(g_config_mutex, portMAX_DELAY);

    switch ((ConfigId_t)config_id) {
    case CONFIG_ID_BME280_INTERVAL:
        memcpy(&resp[1], &g_config.bme280.sample_interval_ms, sizeof(uint16_t));
        break;
    case CONFIG_ID_BME280_TEMP_HIGH:
        memcpy(&resp[1], &g_config.bme280.temp_threshold_high, sizeof(float));
        break;
    case CONFIG_ID_BME280_HUM_HIGH:
        memcpy(&resp[1], &g_config.bme280.humidity_threshold_high, sizeof(float));
        break;
    case CONFIG_ID_BME280_PRES_LOW:
        memcpy(&resp[1], &g_config.bme280.pressure_threshold_low, sizeof(float));
        break;
    case CONFIG_ID_GYRO_INTERVAL:
        memcpy(&resp[1], &g_config.gyro.sample_interval_ms, sizeof(uint16_t));
        break;
    case CONFIG_ID_GYRO_SHOCK_THRESH:
        memcpy(&resp[1], &g_config.gyro.shock_threshold_dps, sizeof(float));
        break;
    case CONFIG_ID_FAN_TARGET_RPM:
        memcpy(&resp[1], &g_config.fan.target_rpm, sizeof(uint16_t));
        break;
    case CONFIG_ID_FAN_PID_KP:
        memcpy(&resp[1], &g_config.fan.pid_kp, sizeof(float));
        break;
    case CONFIG_ID_FAN_PID_KI:
        memcpy(&resp[1], &g_config.fan.pid_ki, sizeof(float));
        break;
    case CONFIG_ID_FAN_PID_KD:
        memcpy(&resp[1], &g_config.fan.pid_kd, sizeof(float));
        break;
    case CONFIG_ID_FAN_SAFE_DUTY:
        resp[1] = g_config.fan.safe_state_duty_cycle;
        break;
    case CONFIG_ID_FLASH_LOG_INTERVAL:
        memcpy(&resp[1], &g_config.flash.log_interval_s, sizeof(uint16_t));
        break;
    default:
        xSemaphoreGive(g_config_mutex);
        return;
    }

    xSemaphoreGive(g_config_mutex);
    send_response(CAN_ID_RESP_CONFIG, resp, 8);
}

/* ---- Log retrieval handler ---------------------------------------------- */

/**
 * @brief Handle CMD_GET_LOG_ENTRY — read index from byte 0, respond with entry.
 *
 * @param rx_data  Received frame payload.
 * @param dlc      Received frame DLC.
 */
static void handle_get_log_entry(const uint8_t *rx_data, uint8_t dlc) {
    if (dlc < 1) {
        return;
    }

    uint8_t index = rx_data[0];
    debug_printf("[CAN] rx log_entry idx=%u", index);

    LogEntry_t entry;
    if (!log_get_entry(index, &entry)) {
        return;
    }

    /* Response: level(1) + source(1) + code(1) + seq(4) = 7 bytes + padding */
    uint8_t resp[8] = {0};
    resp[0]         = (uint8_t)entry.level;
    resp[1]         = (uint8_t)entry.source;
    resp[2]         = (uint8_t)entry.code;
    memcpy(&resp[3], &entry.timestamp_seq, sizeof(uint32_t));

    send_response(CAN_ID_RESP_LOG_ENTRY, resp, 8);
}

/* ---- Maintenance handlers ----------------------------------------------- */

/**
 * @brief Handle CMD_ENTER_MAINT — generate challenge, respond with RESP_ENTER_MAINT.
 *
 * Only accepted in SYS_STATE_ACTIVE. Other states are silently ignored.
 */
static void handle_enter_maint(void) {
    debug_printf("[CAN] rx ENTER_MAINT");

    if (state_machine_get_state() != SYS_STATE_ACTIVE) {
        return;
    }

    uint32_t challenge = 0;
    if (!rng_generate(&challenge)) {
        return;
    }

    maint_challenge       = challenge;
    maint_challenge_valid = true;
    maint_challenge_tick  = xTaskGetTickCount();

    uint8_t resp[8] = {0};
    memcpy(&resp[0], &challenge, sizeof(uint32_t));
    send_response(CAN_ID_RESP_ENTER_MAINT, resp, 8);
}

/**
 * @brief Handle CMD_AUTH_MAINT — verify challenge response, transition to MAINTENANCE.
 *
 * @param rx_data  Received frame payload (4 bytes: uint32_t response).
 * @param dlc      Received frame DLC.
 */
static void handle_auth_maint(const uint8_t *rx_data, uint8_t dlc) {
    if (dlc < 4) {
        return;
    }

    /* Invalidate challenge regardless of outcome */
    bool     valid        = maint_challenge_valid;
    uint32_t challenge    = maint_challenge;
    uint32_t issued_at    = maint_challenge_tick;
    maint_challenge_valid = false;

    uint32_t response = 0;
    memcpy(&response, &rx_data[0], sizeof(uint32_t));

    /* Check timeout */
    uint32_t elapsed = xTaskGetTickCount() - issued_at;
    if (!valid || elapsed > pdMS_TO_TICKS(MAINTENANCE_CHALLENGE_TIMEOUT_MS)) {
        debug_printf("[CAN] rx AUTH_MAINT NACK");
        uint8_t resp[1] = {0x00};
        send_response(CAN_ID_RESP_AUTH_MAINT, resp, 1);
        return;
    }

    /* Verify: response XOR secret == challenge */
    uint32_t expected = challenge ^ MAINTENANCE_SECRET;
    if (response != expected) {
        debug_printf("[CAN] rx AUTH_MAINT NACK");
        uint8_t resp[1] = {0x00};
        send_response(CAN_ID_RESP_AUTH_MAINT, resp, 1);
        return;
    }

    debug_printf("[CAN] rx AUTH_MAINT ok");
    state_machine_request_transition(SYS_STATE_MAINTENANCE);
    uint8_t resp[1] = {0x01};
    send_response(CAN_ID_RESP_AUTH_MAINT, resp, 1);
}

/**
 * @brief Handle CMD_EXIT_MAINT — save config if dirty, transition to ACTIVE.
 *
 * Only accepted in SYS_STATE_MAINTENANCE.
 */
static void handle_exit_maint(void) {
    debug_printf("[CAN] rx EXIT_MAINT");

    if (state_machine_get_state() != SYS_STATE_MAINTENANCE) {
        return;
    }

    /* Save config if dirty — config_save_to_flash handles its own locking */
    if (config_check_and_clear_dirty()) {
        config_save_to_flash();
    }

    state_machine_request_transition(SYS_STATE_ACTIVE);
}

/**
 * @brief Handle CMD_CLEAR_WATCHDOG — clear the SAFE_STATE watchdog latch.
 *
 * Silently ignored unless we are currently in SAFE_STATE.
 */
static void handle_clear_watchdog(void) {
    debug_printf("[CAN] rx CLEAR_WATCHDOG");
    state_machine_clear_watchdog();
}

/**
 * @brief Handle CMD_ENTER_STANDBY — request ACTIVE → STANDBY transition.
 *
 * Only accepted in SYS_STATE_ACTIVE. Silently ignored otherwise.
 */
static void handle_enter_standby(void) {
    debug_printf("[CAN] rx ENTER_STANDBY");
    if (state_machine_get_state() != SYS_STATE_ACTIVE) {
        return;
    }
    state_machine_request_transition(SYS_STATE_STANDBY);
}

/**
 * @brief Handle CMD_WRITE_CONFIG — write a config field by ID.
 *
 * @param rx_data  Received frame payload (byte 0: config_id, bytes 1-7: value).
 * @param dlc      Received frame DLC.
 *
 * Only accepted in SYS_STATE_MAINTENANCE. Silently ignored otherwise.
 */
static void handle_write_config(const uint8_t *rx_data, uint8_t dlc) {
    if (dlc < 2) {
        return;
    }

    if (state_machine_get_state() != SYS_STATE_MAINTENANCE) {
        debug_printf("[CAN] rx write_config REJECTED (not in MAINTENANCE)");
        return;
    }

    uint8_t config_id = rx_data[0];
    debug_printf("[CAN] rx write_config id=0x%02x", config_id);

    void   *field_ptr  = NULL;
    uint8_t field_size = 0;
    if (!config_get_descriptor((ConfigId_t)config_id, &field_ptr, &field_size)) {
        return;
    }

    /* Clamp copy size to available payload */
    uint8_t available = dlc - 1U;
    if (available < field_size) {
        field_size = available;
    }

    xSemaphoreTake(g_config_mutex, portMAX_DELAY);
    memcpy(field_ptr, &rx_data[1], field_size);
    xSemaphoreGive(g_config_mutex);

    config_set_dirty();
}

/* ---- Public API --------------------------------------------------------- */

void can_rx_init(TaskHandle_t rx_task_handle) {
    rx_task = rx_task_handle;
    HAL_CAN_ActivateNotification(&g_hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
    HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
}

void can_rx_notify(void) {
    BaseType_t higher_prio_woken = pdFALSE;
    vTaskNotifyGiveFromISR(rx_task, &higher_prio_woken);
    portYIELD_FROM_ISR(higher_prio_woken);
}

void can_rx_handle(void) {
    CAN_RxHeaderTypeDef header;
    uint8_t             data[8];

    if (HAL_CAN_GetRxMessage(&g_hcan1, CAN_RX_FIFO0, &header, data) == HAL_OK) {
        switch (header.StdId) {
        case CAN_ID_CMD_READ_STATUS:
            handle_read_status(data, header.DLC);
            break;
        case CAN_ID_CMD_READ_CONFIG:
            handle_read_config(data, header.DLC);
            break;
        case CAN_ID_CMD_WRITE_CONFIG:
            handle_write_config(data, header.DLC);
            break;
        case CAN_ID_CMD_ENTER_MAINT:
            handle_enter_maint();
            break;
        case CAN_ID_CMD_AUTH_MAINT:
            handle_auth_maint(data, header.DLC);
            break;
        case CAN_ID_CMD_EXIT_MAINT:
            handle_exit_maint();
            break;
        case CAN_ID_CMD_GET_LOG_ENTRY:
            handle_get_log_entry(data, header.DLC);
            break;
        case CAN_ID_CMD_ENTER_STANDBY:
            handle_enter_standby();
            break;
        case CAN_ID_CMD_CLEAR_WATCHDOG:
            handle_clear_watchdog();
            break;
        default:
            /* Unknown command — ignore */
            break;
        }
    }

    /* Re-enable promptly — hardware FIFO buffers messages while disabled */
    __HAL_CAN_ENABLE_IT(&g_hcan1, CAN_IT_RX_FIFO0_MSG_PENDING);
}
