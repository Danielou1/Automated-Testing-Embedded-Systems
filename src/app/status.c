/**
 * @file status.c
 * @brief Status initialisation — zeroes g_status and sets boot defaults.
 * @ingroup app
 */
#include "status.h"
#include <string.h>

Status_t g_status;

SemaphoreHandle_t g_status_bme280_mutex;
SemaphoreHandle_t g_status_gyro_mutex;
SemaphoreHandle_t g_status_fan_mutex;
SemaphoreHandle_t g_status_flash_mutex;

void status_init(void) {
    memset(&g_status, 0, sizeof(g_status));
    g_status.system.state         = SYS_STATE_BOOT;
    g_status.system.config_source = CONFIG_FROM_DEFAULT;
}
