/**
 * @file ecg_update_service.h
 * @brief Adapt the legacy UART update protocol to the YiCore MCUboot update module.
 * @author Don
 * @date 2026-07-28
 * @version 1.0.0
 */

#ifndef ECG_UPDATE_SERVICE_H
#define ECG_UPDATE_SERVICE_H

#include <stdbool.h>
#include <stdint.h>

#include "yi_device.h"

/**
 * @brief Initialize partitions, protocol state, and delayed image confirmation.
 * @param uart Ready USART1 device shared with the ECG protocol.
 * @return Zero on success, otherwise -1.
 */
int ecg_update_service_init(yi_device_t *uart);

/**
 * @brief Feed one byte from the shared UART receive stream.
 * @param byte Received byte; parsing and flash work occur in main-loop context.
 */
void ecg_update_service_feed(uint8_t byte);

/**
 * @brief Run delayed confirmation while the application transport remains healthy.
 * @param healthy True when the UART DMA service is ready and has no overrun.
 */
void ecg_update_service_process(bool healthy);

/**
 * @brief Report whether an image download is currently active.
 * @return True during BEGIN-to-FINISH reception.
 */
bool ecg_update_service_active(void);

#endif
