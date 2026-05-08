/**
 * @file main.c
 * @brief Application entry point — peripheral init, FreeRTOS task creation, and ISR handlers.
 *
 * Initialisation order: HAL → clock → debug UART → app-level init (log, config,
 * status, state machine) → sensor drivers → peripheral stubs → LCD → CAN →
 * mutex → FreeRTOS tasks → scheduler.
 *
 * @note CAN init must run after LCD init because PA11/PA12 are shared with
 *       BSP LTDC (R4/R5). CAN reclaims the pins — only red colour bits are lost.
 */
#include "FreeRTOS.h"
#include "bme280.h"
#include "can.h"
#include "can_rx.h"
#include "can_tx.h"
#include "config.h"
#include "debug.h"
#include "fan.h"
#include "gyro.h"
#include "lcd.h"
#include "log.h"
#include "pid.h"
#include "reset.h"
#include "rng.h"
#include "semphr.h"
#include "state_machine.h"
#include "status.h"
#include "stm32f429i_discovery_sdram.h"
#include "stm32f4xx_hal.h"
#include "system_clock.h"
#include "task.h"
#include "watchdog.h"

#include <math.h>

/** Fan PID instance — lives in task_fan's module scope. */
static Pid_t fan_pid;

/* ---- FreeRTOS task functions -------------------------------------------- */

/**
 * @brief BME280 sensor task — reads sensor, updates g_status, broadcasts CAN.
 *
 * @param pvParameters  Unused.
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void task_bme280(void *pvParameters) {
    (void) pvParameters;
    uint32_t seq = 0;

    for (;;) {
        if (state_machine_get_state() == SYS_STATE_MAINTENANCE) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        float temp;
        float hum;
        float pres;
        bool read_ok = bme280.read_all(&temp, &hum, &pres);
        if (read_ok) {
            /* Compute threshold mask first (reads g_config; no g_status lock held) */
            uint8_t mask = 0;
            if (temp > g_config.bme280.temp_threshold_high) {
                mask |= BME280_THRESH_TEMP_HIGH;
            }
            if (hum > g_config.bme280.humidity_threshold_high) {
                mask |= BME280_THRESH_HUM_HIGH;
            }
            if (pres < g_config.bme280.pressure_threshold_low) {
                mask |= BME280_THRESH_PRES_LOW;
            }

            /* Coherent write of the bme280 section */
            xSemaphoreTake(g_status_bme280_mutex, portMAX_DELAY);
            g_status.bme280.last_temp = temp;
            g_status.bme280.last_humidity = hum;
            g_status.bme280.last_pressure = pres;
            g_status.bme280.sensor_ok = true;
            g_status.bme280.threshold_exceeded = mask;
            xSemaphoreGive(g_status_bme280_mutex);

            seq++;
            debug_printf("[BME280] T=%.1f H=%.1f P=%.1f", (double) temp, (double) hum, (double) pres);

            if (mask & BME280_THRESH_TEMP_HIGH) {
                debug_printf("[BME280] threshold: temp");
            }
            if (mask & BME280_THRESH_HUM_HIGH) {
                debug_printf("[BME280] threshold: humidity");
            }
            if (mask & BME280_THRESH_PRES_LOW) {
                debug_printf("[BME280] threshold: pressure");
            }

            /* Broadcast CAN when ACTIVE */
            if (state_machine_get_state() == SYS_STATE_ACTIVE) {
                can_tx_broadcast_bme280(temp, hum, pres, seq);
                debug_printf("[CAN] bme280 tx seq=%lu", (unsigned long) seq);
            }
        } else {
            xSemaphoreTake(g_status_bme280_mutex, portMAX_DELAY);
            g_status.bme280.sensor_ok = false;
            xSemaphoreGive(g_status_bme280_mutex);
            debug_printf("[BME280] read FAILED");
        }

        vTaskDelay(pdMS_TO_TICKS(g_config.bme280.sample_interval_ms));
    }
}

/**
 * @brief Gyroscope sensor task — reads gyro, detects shock, broadcasts CAN.
 *
 * @param pvParameters  Unused.
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void task_gyro(void *pvParameters) {
    (void) pvParameters;
    uint32_t seq = 0;

    for (;;) {
        if (state_machine_get_state() == SYS_STATE_MAINTENANCE) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        float x;
        float y;
        float z;
        if (gyro.read_xyz(&x, &y, &z)) {
            /* Shock detection */
            float max_rate = fabsf(x);
            if (fabsf(y) > max_rate) {
                max_rate = fabsf(y);
            }
            if (fabsf(z) > max_rate) {
                max_rate = fabsf(z);
            }
            bool shock = (max_rate > g_config.gyro.shock_threshold_dps);

            /* Coherent write of the gyro section */
            xSemaphoreTake(g_status_gyro_mutex, portMAX_DELAY);
            g_status.gyro.current_x_dps = x;
            g_status.gyro.current_y_dps = y;
            g_status.gyro.current_z_dps = z;
            g_status.gyro.sensor_ok = true;
            g_status.gyro.shock_detected = shock;
            xSemaphoreGive(g_status_gyro_mutex);

            seq++;
            debug_printf("[GYRO] X=%.1f Y=%.1f Z=%.1f", (double) x, (double) y, (double) z);

            if (shock) {
                debug_printf("[GYRO] shock detected");
            }

            /* Broadcast CAN when ACTIVE */
            if (state_machine_get_state() == SYS_STATE_ACTIVE) {
                can_tx_broadcast_gyro(x, y, z, seq);
                debug_printf("[CAN] gyro tx seq=%lu", (unsigned long) seq);
            }
        } else {
            xSemaphoreTake(g_status_gyro_mutex, portMAX_DELAY);
            g_status.gyro.sensor_ok = false;
            xSemaphoreGive(g_status_gyro_mutex);
            debug_printf("[GYRO] read FAILED");
        }

        vTaskDelay(pdMS_TO_TICKS(g_config.gyro.sample_interval_ms));
    }
}

/** Task handle for CAN RX — used by ISR to send notifications. */
static TaskHandle_t can_rx_task_handle;

/**
 * @brief CAN receive task — blocks on notification, dispatches commands.
 *
 * @param pvParameters  Unused.
 */
static void task_can_rx(void *pvParameters) {
    (void) pvParameters;
    can_rx_init(can_rx_task_handle);

    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        can_rx_handle();
    }
}

/**
 * @brief Fan control task — 50 ms PID loop, MAINTENANCE pause/resume.
 *
 * On first entry to ACTIVE (and on every MAINTENANCE → ACTIVE transition) the
 * tacho history and PID state are reset and a `LOG_CODE_FAN_PID_START` entry
 * is logged.
 *
 * @param pvParameters  Unused.
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
static void task_fan(void *pvParameters) {
    (void) pvParameters;

    /* 50 ms loop: as ticks for vTaskDelay, as seconds for pid_update (which
     * integrates/differentiates in real units). */
    const TickType_t period = pdMS_TO_TICKS(50);
    const float dt_s = 0.050F;

    /* Local state that persists across iterations (task never returns). */
    bool pid_started = false;  /* Are we currently running a PID session */
    uint32_t tick_counter = 0; /* Counts 50 ms ticks — log once every 20 (1 Hz) */

    /* Pre-init so the PID struct is sane even before the first ACTIVE entry. */
    pid_init(&fan_pid, g_config.fan.pid_kp, g_config.fan.pid_ki, g_config.fan.pid_kd, 0.0F, 100.0F);

    for (;;) {
        SystemState_t st = state_machine_get_state();

        /* --- MAINTENANCE: cut power once on entry, then idle-poll -------- */
        if (st == SYS_STATE_MAINTENANCE) {
            if (pid_started) {
                /* Pause the loop. Host may be rewriting PID gains / target. */
                fan.set_duty(0U);
                xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
                g_status.fan.pid_active = false;
                g_status.fan.current_duty_cycle = 0U;
                xSemaphoreGive(g_status_fan_mutex);
                pid_started = false;
                debug_printf("[FAN] paused (MAINTENANCE)");
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        /* --- SAFE_STATE: fan is at fixed safe duty (set by state_machine on
         * entry). We still sample the tacho so status reports fresh RPM. -- */
        if (st == SYS_STATE_SAFE) {
            if (pid_started) {
                pid_started = false;
            }
            uint16_t rpm = fan.get_rpm();
            xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
            g_status.fan.current_rpm = rpm;
            xSemaphoreGive(g_status_fan_mutex);
            vTaskDelay(period);
            continue;
        }

        /* --- BOOT / SELFTEST / FAULT / STANDBY -------------------------- */
        /* Nothing to do — PWM is already 0 from fan.init() or the pause above. */
        if (st != SYS_STATE_ACTIVE) {
            vTaskDelay(period);
            continue;
        }

        /* --- ACTIVE: first iteration after an entry ---------------------- */
        if (!pid_started) {
            /* Drop any stale tacho edges so RPM reflects the fresh session. */
            fan.reset_tacho();
            /* Re-init PID: picks up gains changed in MAINTENANCE and clears
             * integral/derivative history from the previous session. */
            pid_init(&fan_pid, g_config.fan.pid_kp, g_config.fan.pid_ki, g_config.fan.pid_kd, 0.0F, 100.0F);
            pid_started = true;
            tick_counter = 0;
            log_write(LOG_LEVEL_INFO, LOG_SOURCE_FAN, LOG_CODE_FAN_PID_START);
            xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
            g_status.fan.pid_active = true;
            xSemaphoreGive(g_status_fan_mutex);
            debug_printf("[FAN] resumed");
        }

        /* --- ACTIVE: every iteration ------------------------------------- */
        uint16_t rpm = fan.get_rpm(); /* 0 if no recent tacho edge */

        /* PID math: float 0–100 percent. Passed through to the driver with
         * full resolution (the PWM timer has 1200 steps, not 100). The uint8
         * conversion is only for status/CAN/LCD reporting, where whole
         * percent is the right granularity. */
        float duty_f = pid_update(&fan_pid, (float) g_config.fan.target_rpm, (float) rpm, dt_s);
        fan.set_duty(duty_f);
        uint8_t duty_u = (uint8_t) lroundf(duty_f);

        /* Publish a coherent snapshot so CAN STATUS_ID_FAN readers see
         * all-old or all-new, never a torn mix. */
        xSemaphoreTake(g_status_fan_mutex, portMAX_DELAY);
        g_status.fan.current_rpm = rpm;
        g_status.fan.current_duty_cycle = duty_u;
        g_status.fan.pid_active = true;
        xSemaphoreGive(g_status_fan_mutex);

        /* 1 Hz heartbeat line. */
        tick_counter++;
        if ((tick_counter % 20U) == 0U) {
            debug_printf("[FAN] RPM=%u duty=%u%% target=%u", (unsigned) rpm, (unsigned) duty_u,
                         (unsigned) g_config.fan.target_rpm);
        }

        vTaskDelay(period);
    }
}

/**
 * @brief Config persistence task — periodically writes dirty config to flash.
 *
 * Checks the dirty flag every CONFIG_WRITE_INTERVAL_MS. If set, snapshots
 * g_config under mutex and writes to flash sector 12.
 *
 * @param pvParameters  Unused.
 */
static void task_config(void *pvParameters) {
    (void) pvParameters;
    for (;;) {
        if (state_machine_get_state() == SYS_STATE_MAINTENANCE) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        if (config_check_and_clear_dirty()) {
            config_save_to_flash();
        }

        vTaskDelay(pdMS_TO_TICKS(CONFIG_WRITE_INTERVAL_MS));
    }
}

/**
 * @brief State machine task — runs state transitions periodically.
 *
 * @param pvParameters  Unused.
 */
static void task_state(void *pvParameters) {
    (void) pvParameters;
    for (;;) {
        state_machine_run();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/**
 * @brief LCD display task — assembles display data from g_status and updates LCD.
 *
 * @param pvParameters  Unused.
 */
static void task_lcd(void *pvParameters) {
    (void) pvParameters;
    for (;;) {
        SystemState_t st = state_machine_get_state();
        LcdDisplayData_t disp = {
            .state_name = state_machine_get_state_name(st),
            .uptime_s = g_status.system.uptime_s,
            .temperature = g_status.bme280.last_temp,
            .humidity = g_status.bme280.last_humidity,
            .pressure = g_status.bme280.last_pressure,
            .threshold_mask = g_status.bme280.threshold_exceeded,
            .gyro_x_dps = g_status.gyro.current_x_dps,
            .gyro_y_dps = g_status.gyro.current_y_dps,
            .gyro_z_dps = g_status.gyro.current_z_dps,
            .shock_detected = g_status.gyro.shock_detected,
            .config_source = (uint8_t) g_status.system.config_source,
            .fan_rpm = g_status.fan.current_rpm,
            .fan_duty = g_status.fan.current_duty_cycle,
            .fan_pid_active = g_status.fan.pid_active,
            .fault_countdown_s = state_machine_get_fault_countdown_s(),
            .bme280_ok = g_status.bme280.sensor_ok,
            .gyro_ok = g_status.gyro.sensor_ok,
            .last_reset_reason = g_status.system.last_reset_reason,
        };
        lcd_update(&disp);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/**
 * @brief Watchdog servicing task — refreshes IWDG every 100 ms.
 *
 * Runs at priority 1 alone, below every other task, so that a busy-loop in
 * any higher-priority task starves this one and the IWDG fires.
 *
 * @param pvParameters  Unused.
 */
static void task_watchdog(void *pvParameters) {
    (void) pvParameters;
    for (;;) {
        watchdog_refresh();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* ---- Main --------------------------------------------------------------- */

/**
 * @brief Application entry point — HAL/clock init, reset-reason handling, peripheral
 *        and FreeRTOS task creation, then `vTaskStartScheduler()`.
 *
 * Init sequence: HAL_Init → SystemClock_Config → reset reason → silent STANDBY
 * re-entry path → debug UART → app modules → drivers → LCD → CAN → mutexes →
 * tasks → scheduler.
 *
 * @return Should never return. The infinite loop after `vTaskStartScheduler()`
 *         is a defensive guard against scheduler exit (out-of-heap, fatal config).
 */
// NOLINTNEXTLINE(readability-function-cognitive-complexity)
int main(void) {
    HAL_Init();
    SystemClock_Config();

    /* Reset reason read first — drives the silent STANDBY re-entry below
     * and the normal INIT log line once UART is up. */
    ResetReason_t reset_reason = reset_reason_detect();

    /* F429 cannot freeze IWDG in STANDBY, so the first STANDBY entry wakes
     * itself ~250 ms later via IWDG reset. We detect that wake here (SBF
     * set, PIN not set) and re-enter STANDBY before any further init —
     * crucially before watchdog_init(), so IWDG stays off and the chip
     * remains dormant until the user presses NRST. */
    if (reset_reason == RESET_REASON_STANDBY) {
        __HAL_RCC_PWR_CLK_ENABLE();
        /* Re-arm WKUP1 so the USER button (PA0 / B1) can wake the chip on
         * this (now IWDG-free) STANDBY. */
        HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1);
        __HAL_PWR_CLEAR_FLAG(PWR_FLAG_WU);
        HAL_PWR_EnterSTANDBYMode();
        for (;;) {
        }
    }

    debug_init();

    /* LCD init first — BSP_LCD_Init (SDRAM + ILI9341) exceeds the 250 ms
     * watchdog window, so it must run before watchdog_init(). BSP also
     * reconfigures PA11/PA12 as LTDC, so CAN must still init after. */
    if (lcd_driver_init()) {
        debug_printf("[INIT] LCD ok");
    } else {
        debug_printf("[INIT] LCD FAILED");
    }

    debug_printf("[INIT] Reset reason: %s", reset_reason_name(reset_reason));

    /* Watchdog first — once started it cannot be stopped, and every later
     * init step is covered by refreshes sprinkled between them. */
    if (watchdog_init()) {
        debug_printf("[INIT] Watchdog ok");
    } else {
        debug_printf("[INIT] Watchdog FAILED");
    }

    /* Application-level init */
    log_init();
    config_init();
    status_init();
    state_machine_init();
    g_status.system.last_reset_reason = reset_reason;
    watchdog_refresh();

    /* BME280 sensor init (driver owns I2C3) */
    if (bme280.init()) {
        g_status.bme280.sensor_ok = true;
        debug_printf("[INIT] BME280 ok");
    } else {
        g_status.bme280.sensor_ok = false;
        debug_printf("[INIT] BME280 FAILED");
    }
    watchdog_refresh();

    /* Gyroscope init (BSP owns SPI5 internally) */
    if (gyro.init()) {
        g_status.gyro.sensor_ok = true;
        debug_printf("[INIT] GYRO ok");
    } else {
        g_status.gyro.sensor_ok = false;
        debug_printf("[INIT] GYRO FAILED");
    }
    watchdog_refresh();

    /* Fan driver init (TIM3 PWM on PB4, TIM2 input capture on PA0) */
    if (fan.init()) {
        debug_printf("[INIT] FAN ok");
    } else {
        debug_printf("[INIT] FAN FAILED");
    }
    watchdog_refresh();

    /* RNG init for maintenance challenge generation */
    if (rng_init()) {
        debug_printf("[INIT] RNG ok");
    } else {
        debug_printf("[INIT] RNG FAILED");
    }
    watchdog_refresh();

    /* Load config from flash (falls back to defaults on CRC failure) */
    config_load_from_flash();
    watchdog_refresh();

    /* CAN1 init AFTER LCD — reclaims PA11/PA12 from LTDC for CAN1 AF9 */
    if (can_peripheral_init()) {
        debug_printf("[INIT] CAN ok");
    } else {
        debug_printf("[INIT] CAN FAILED");
    }
    watchdog_refresh();

    /* Log entry count after boot */
    debug_printf("[LOG] %u entries", log_get_count());

    /* Create shared resources (must be after peripheral init — FreeRTOS
     * critical sections leave BASEPRI elevated before the scheduler starts,
     * which would block SysTick and break HAL_Delay in peripheral init). */
    g_status_bme280_mutex = xSemaphoreCreateMutex();
    g_status_gyro_mutex = xSemaphoreCreateMutex();
    g_status_fan_mutex = xSemaphoreCreateMutex();
    g_status_flash_mutex = xSemaphoreCreateMutex();
    g_config_mutex = xSemaphoreCreateMutex();

    /* Create FreeRTOS tasks — priorities shifted up by one vs. earlier TBs
     * so that task_watchdog occupies priority 1 alone. Any busy-loop in a
     * task at priority ≥ 2 starves the watchdog refresh and the IWDG fires. */
    xTaskCreate(task_bme280, "bme280", 512, NULL, 3, NULL);
    xTaskCreate(task_gyro, "gyro", 512, NULL, 3, NULL);
    xTaskCreate(task_can_rx, "can_rx", 256, NULL, 4, &can_rx_task_handle);
    xTaskCreate(task_fan, "fan", 256, NULL, 3, NULL);
    xTaskCreate(task_config, "config", 512, NULL, 3, NULL);
    xTaskCreate(task_state, "state", 512, NULL, 4, NULL);
    xTaskCreate(task_lcd, "lcd", 512, NULL, 2, NULL);
    xTaskCreate(task_watchdog, "watchdog", 128, NULL, 1, NULL);

    vTaskStartScheduler();

    while (1) {
    }
}

/* ---- Interrupt handlers ------------------------------------------------- */

/** @brief FreeRTOS port hook — kernel SysTick processing. Defined by the GCC_ARM_CM4F port. */
extern void xPortSysTickHandler(void);

/**
 * @brief SysTick interrupt handler — drives HAL tick and FreeRTOS scheduler.
 */
void SysTick_Handler(void) {
    HAL_IncTick();
    if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
        xPortSysTickHandler();
    }
}

/** @brief DMA2 Stream0 interrupt — forwards to BSP SDRAM DMA handler. */
void DMA2_Stream0_IRQHandler(void) { BSP_SDRAM_DMA_IRQHandler(); }

/** @brief TIM2 interrupt — forwards to fan driver's input-capture handler. */
void TIM2_IRQHandler(void) { fan_tim2_irq_handler(); }

/**
 * @brief CAN1 RX FIFO0 interrupt handler.
 */
void CAN1_RX0_IRQHandler(void) { HAL_CAN_IRQHandler(&g_hcan1); }

/**
 * @brief HAL callback when a CAN message is pending in RX FIFO0.
 *
 * The FIFO0 message-pending interrupt is level-triggered — it fires as long as
 * the FIFO is non-empty.  Since we defer message reading to the task, we must
 * disable the interrupt here to prevent an ISR storm.  The task re-enables it
 * after draining the FIFO.
 *
 * @param hcan  CAN handle (expected to be g_hcan2).
 */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    if (hcan->Instance == CAN1) {
        __HAL_CAN_DISABLE_IT(hcan, CAN_IT_RX_FIFO0_MSG_PENDING);
        can_rx_notify();
    }
}

/* ---- FreeRTOS required callbacks ---------------------------------------- */

/**
 * @brief FreeRTOS stack overflow hook — hangs for debugger inspection.
 *
 * @param xTask       Handle of the offending task.
 * @param pcTaskName  Name string of the offending task.
 */
// NOLINTNEXTLINE(readability-non-const-parameter)
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
    (void) xTask;
    (void) pcTaskName;
    while (1) {
    }
}
