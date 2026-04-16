/**
 * @file can_tx.c
 * @brief CAN TX broadcast implementation — packs float + seq into CAN frames.
 * @ingroup can
 */
#include "can_tx.h"
#include "can.h"
#include "can_protocol.h"
#include <string.h>

/**
 * @brief Send a single CAN frame with a float + seq counter payload.
 *
 * @param id     Standard CAN frame ID.
 * @param value  Float value to pack into bytes 0-3.
 * @param seq    Sequence counter to pack into bytes 4-7.
 */
static void send_float_frame(uint32_t id, float value, uint32_t seq) {
    CAN_TxHeaderTypeDef header = {0};
    header.StdId               = id;
    header.IDE                 = CAN_ID_STD;
    header.RTR                 = CAN_RTR_DATA;
    header.DLC                 = 8;
    header.TransmitGlobalTime  = DISABLE;

    uint8_t payload[8];
    memcpy(&payload[0], &value, sizeof(float));
    memcpy(&payload[4], &seq, sizeof(uint32_t));

    uint32_t mailbox;
    HAL_CAN_AddTxMessage(&g_hcan1, &header, payload, &mailbox);
}

void can_tx_broadcast_bme280(float temp, float hum, float pres, uint32_t seq) {
    send_float_frame(CAN_ID_BROADCAST_BME280_TEMP, temp, seq);
    send_float_frame(CAN_ID_BROADCAST_BME280_HUM, hum, seq);
    send_float_frame(CAN_ID_BROADCAST_BME280_PRES, pres, seq);
}

void can_tx_broadcast_gyro(float x, float y, float z, uint32_t seq) {
    send_float_frame(CAN_ID_BROADCAST_GYRO_X, x, seq);
    send_float_frame(CAN_ID_BROADCAST_GYRO_Y, y, seq);
    send_float_frame(CAN_ID_BROADCAST_GYRO_Z, z, seq);
}

void can_tx_broadcast_safe_state(void) {
    CAN_TxHeaderTypeDef header = {0};
    header.StdId               = CAN_ID_BROADCAST_SAFE_STATE;
    header.IDE                 = CAN_ID_STD;
    header.RTR                 = CAN_RTR_DATA;
    header.DLC                 = 8;
    header.TransmitGlobalTime  = DISABLE;

    uint8_t payload[8] = {0};

    uint32_t mailbox;
    HAL_CAN_AddTxMessage(&g_hcan1, &header, payload, &mailbox);
}
