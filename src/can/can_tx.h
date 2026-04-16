/**
 * @file can_tx.h
 * @brief CAN TX broadcast functions — sensor data frames to the host.
 * @ingroup can
 */
#ifndef CAN_TX_H
#define CAN_TX_H

#include <stdint.h>

/**
 * @brief Broadcast BME280 sensor data over CAN (frames 0x100-0x102).
 *
 * Each frame carries a float value (bytes 0-3) and the sequence counter
 * (bytes 4-7), both in little-endian byte order.
 *
 * @param temp  Temperature in degrees Celsius.
 * @param hum   Relative humidity in percent.
 * @param pres  Pressure in hPa.
 * @param seq   Sequence counter.
 */
void can_tx_broadcast_bme280(float temp, float hum, float pres, uint32_t seq);

/**
 * @brief Broadcast gyroscope data over CAN (frames 0x103-0x105).
 *
 * Each frame carries a float value (bytes 0-3) and the sequence counter
 * (bytes 4-7), both in little-endian byte order.
 *
 * @param x    Angular rate around X axis in degrees/second.
 * @param y    Angular rate around Y axis in degrees/second.
 * @param z    Angular rate around Z axis in degrees/second.
 * @param seq  Sequence counter.
 */
void can_tx_broadcast_gyro(float x, float y, float z, uint32_t seq);

/**
 * @brief One-shot broadcast of SAFE_STATE entry (frame 0x106).
 *
 * Payload: all 8 bytes zero (reserved for future use).
 */
void can_tx_broadcast_safe_state(void);

#endif /* CAN_TX_H */
