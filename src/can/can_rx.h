/**
 * @file can_rx.h
 * @brief CAN RX command handler — interrupt-driven reception and dispatch.
 * @ingroup can
 */
#ifndef CAN_RX_H
#define CAN_RX_H

#include "FreeRTOS.h"
#include "task.h"

/**
 * @brief Initialise CAN RX — enable FIFO0 message-pending interrupt.
 *
 * @param rx_task_handle  Handle of the task to notify on frame reception.
 * @pre can_peripheral_init() has been called and CAN1 is started.
 */
void can_rx_init(TaskHandle_t rx_task_handle);

/**
 * @brief Notify the CAN RX task from the ISR callback.
 *
 * @warning ISR context only — calls vTaskNotifyGiveFromISR() and
 *          portYIELD_FROM_ISR(). Must not be called from task context.
 */
void can_rx_notify(void);

/**
 * @brief Read a pending CAN frame and dispatch the command.
 *
 * Called from the CAN RX task after receiving a notification.
 * Re-enables the FIFO0 message-pending interrupt after draining.
 */
void can_rx_handle(void);

#endif /* CAN_RX_H */
