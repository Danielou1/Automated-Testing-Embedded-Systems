/**
 * @file lcd.c
 * @brief LCD display driver — BSP ILI9341 init and text-based UI rendering.
 * @ingroup drivers
 */
#include "lcd.h"

#include "bme280.h"
#include "reset.h"
#include "stm32f429i_discovery_lcd.h"

#include <stdio.h>
#include <string.h>

/** Footer line index used for the persistent "Last reset" indicator. */
#define LCD_FOOTER_LINE 17U

/** Total text lines on the 240x320 display with Font16 (≈19 lines). */
#define LCD_TOTAL_LINES 19U

/**
 * @brief Initialise BSP LCD (LTDC, SDRAM, ILI9341).
 *
 * @note BSP reconfigures PA11/PA12 as LTDC R4/R5. CAN init must run after
 *       this function to reclaim those pins.
 *
 * @retval true  BSP_LCD_Init() succeeded and display is ready.
 * @retval false BSP LCD initialisation failed.
 */
bool lcd_driver_init(void) {
    if (BSP_LCD_Init() != LCD_OK) {
        return false;
    }

    BSP_LCD_LayerDefaultInit(LCD_BACKGROUND_LAYER, LCD_FRAME_BUFFER);
    BSP_LCD_SelectLayer(LCD_BACKGROUND_LAYER);
    BSP_LCD_SetBackColor(LCD_COLOR_BLACK);
    BSP_LCD_SetTextColor(LCD_COLOR_WHITE);
    BSP_LCD_SetFont(&Font16);
    BSP_LCD_Clear(LCD_COLOR_BLACK);

    return true;
}

/**
 * @brief Render the persistent "Last reset" footer line.
 *
 * @param data  Pointer to display data struct; only `last_reset_reason` is used.
 */
static void render_footer(const LcdDisplayData_t *data) {
    char line[32];
    BSP_LCD_ClearStringLine(LCD_FOOTER_LINE);
    (void) snprintf(line, sizeof(line), "Last reset: %s", reset_reason_name(data->last_reset_reason));
    BSP_LCD_DisplayStringAtLine(LCD_FOOTER_LINE, (uint8_t *) line);
}

/**
 * @brief Render the FAULT screen — large banner, countdown, per-sensor status.
 *
 * @param data  Pointer to display data struct.
 */
static void render_fault(const LcdDisplayData_t *data) {
    char line[32];

    for (uint8_t i = 0; i < LCD_TOTAL_LINES; i++) {
        BSP_LCD_ClearStringLine(i);
    }

    BSP_LCD_DisplayStringAtLine(2, (uint8_t *) "        FAULT");
    (void) snprintf(line, sizeof(line), "     Reset in %us", (unsigned) data->fault_countdown_s);
    BSP_LCD_DisplayStringAtLine(4, (uint8_t *) line);

    (void) snprintf(line, sizeof(line), " BME280:%s  GYRO:%s", data->bme280_ok ? "OK  " : "FAIL",
                    data->gyro_ok ? "OK  " : "FAIL");
    BSP_LCD_DisplayStringAtLine(7, (uint8_t *) line);

    render_footer(data);
}

/**
 * @brief Render the normal operational layout.
 *
 * Layout:
 *   Line 0:  State: `STATE`
 *   Line 1:  Uptime: `N`s
 *   Line 2:  Cfg: FLASH / DEFAULT
 *   Line 3:  --- BME280 ---
 *   Line 4:  Temp:  `val` C  [!]
 *   Line 5:  Hum:   `val` %  [!]
 *   Line 6:  Pres: `val` hPa [!]
 *   Line 8:  --- Gyroscope ---
 *   Line 9:  X: `val` dps
 *   Line 10: Y: `val` dps
 *   Line 11: Z: `val` dps
 *   Line 12: SHOCK
 *   Line 13: --- Fan ---
 *   Line 14: RPM:`v` Duty:`v`%
 *   Line 15: PID
 *   Line 17: Last reset: `reason`
 *
 * @param data  Pointer to display data struct.
 */
static void render_normal(const LcdDisplayData_t *data) {
    char line[32];

    /* System info */
    BSP_LCD_ClearStringLine(0);
    (void) snprintf(line, sizeof(line), "State: %s", data->state_name);
    BSP_LCD_DisplayStringAtLine(0, (uint8_t *) line);

    BSP_LCD_ClearStringLine(1);
    (void) snprintf(line, sizeof(line), "Uptime: %lus", (unsigned long) data->uptime_s);
    BSP_LCD_DisplayStringAtLine(1, (uint8_t *) line);

    BSP_LCD_ClearStringLine(2);
    (void) snprintf(line, sizeof(line), "Cfg: %s", data->config_source == 0 ? "FLASH" : "DEFAULT");
    BSP_LCD_DisplayStringAtLine(2, (uint8_t *) line);

    /* BME280 section */
    BSP_LCD_ClearStringLine(3);
    BSP_LCD_DisplayStringAtLine(3, (uint8_t *) "--- BME280 ---");

    BSP_LCD_ClearStringLine(4);
    (void) snprintf(line, sizeof(line), "Temp:  %.1f C  %s", (double) data->temperature,
                    (data->threshold_mask & BME280_THRESH_TEMP_HIGH) ? "[!]" : "");
    BSP_LCD_DisplayStringAtLine(4, (uint8_t *) line);

    BSP_LCD_ClearStringLine(5);
    (void) snprintf(line, sizeof(line), "Hum:   %.1f %%  %s", (double) data->humidity,
                    (data->threshold_mask & BME280_THRESH_HUM_HIGH) ? "[!]" : "");
    BSP_LCD_DisplayStringAtLine(5, (uint8_t *) line);

    BSP_LCD_ClearStringLine(6);
    (void) snprintf(line, sizeof(line), "Pres: %.0f hPa %s", (double) data->pressure,
                    (data->threshold_mask & BME280_THRESH_PRES_LOW) ? "[!]" : "");
    BSP_LCD_DisplayStringAtLine(6, (uint8_t *) line);

    /* Gyroscope section */
    BSP_LCD_ClearStringLine(8);
    BSP_LCD_DisplayStringAtLine(8, (uint8_t *) "--- Gyroscope ---");

    BSP_LCD_ClearStringLine(9);
    (void) snprintf(line, sizeof(line), "X: %.1f dps", (double) data->gyro_x_dps);
    BSP_LCD_DisplayStringAtLine(9, (uint8_t *) line);

    BSP_LCD_ClearStringLine(10);
    (void) snprintf(line, sizeof(line), "Y: %.1f dps", (double) data->gyro_y_dps);
    BSP_LCD_DisplayStringAtLine(10, (uint8_t *) line);

    BSP_LCD_ClearStringLine(11);
    (void) snprintf(line, sizeof(line), "Z: %.1f dps", (double) data->gyro_z_dps);
    BSP_LCD_DisplayStringAtLine(11, (uint8_t *) line);

    BSP_LCD_ClearStringLine(12);
    (void) snprintf(line, sizeof(line), "%s", data->shock_detected ? "SHOCK" : "     ");
    BSP_LCD_DisplayStringAtLine(12, (uint8_t *) line);

    /* Fan section */
    BSP_LCD_ClearStringLine(13);
    BSP_LCD_DisplayStringAtLine(13, (uint8_t *) "--- Fan ---");

    BSP_LCD_ClearStringLine(14);
    (void) snprintf(line, sizeof(line), "RPM:%u Duty:%u%%", (unsigned) data->fan_rpm, (unsigned) data->fan_duty);
    BSP_LCD_DisplayStringAtLine(14, (uint8_t *) line);

    BSP_LCD_ClearStringLine(15);
    (void) snprintf(line, sizeof(line), "%s", data->fan_pid_active ? "PID" : "   ");
    BSP_LCD_DisplayStringAtLine(15, (uint8_t *) line);

    render_footer(data);
}

/**
 * @brief Render the SAFE_STATE screen — banner and exit instructions.
 *
 * @param data  Pointer to display data struct.
 */
static void render_safe_state(const LcdDisplayData_t *data) {
    char line[32];

    for (uint8_t i = 0; i < LCD_TOTAL_LINES; i++) {
        BSP_LCD_ClearStringLine(i);
    }

    BSP_LCD_DisplayStringAtLine(2, (uint8_t *) "     SAFE STATE");
    BSP_LCD_DisplayStringAtLine(4, (uint8_t *) " Cause: watchdog");
    BSP_LCD_DisplayStringAtLine(7, (uint8_t *) " Send CMD_CLEAR_WD");

    (void) snprintf(line, sizeof(line), " Uptime: %lus", (unsigned long) data->uptime_s);
    BSP_LCD_DisplayStringAtLine(9, (uint8_t *) line);

    render_footer(data);
}

/**
 * @brief Render the STANDBY splash — short banner shown briefly before HAL_PWR_EnterSTANDBYMode().
 */
static void render_standby(void) {
    for (uint8_t i = 0; i < LCD_TOTAL_LINES; i++) {
        BSP_LCD_ClearStringLine(i);
    }
    BSP_LCD_DisplayStringAtLine(4, (uint8_t *) "       STANDBY");
    BSP_LCD_DisplayStringAtLine(6, (uint8_t *) "   Going to sleep...");
}

void lcd_update(const LcdDisplayData_t *data) {
    if (strcmp(data->state_name, "FAULT") == 0) {
        render_fault(data);
    } else if (strcmp(data->state_name, "STANDBY") == 0) {
        render_standby();
    } else if (strcmp(data->state_name, "SAFE_STATE") == 0) {
        render_safe_state(data);
    } else {
        render_normal(data);
    }
}
