/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Software health / watchdog monitor that detects stalled sensor threads
 * when no heartbeat is observed within CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS.
 */

#ifndef HEALTH_MON_H
#define HEALTH_MON_H

#include "sensorhub_types.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Evaluate whether a sensor has exceeded the watchdog timeout.
 * Pure function exposed for unit testing.
 */
bool health_mon_is_stalled(int64_t now_ms, int64_t last_heartbeat_ms, int64_t timeout_ms);

/**
 * Check all sensors at time now_ms and update processor stalled status.
 * Returns bitmask of currently stalled sensors (bit i = sensor i).
 */
uint32_t health_mon_check_all(int64_t now_ms, int64_t timeout_ms);

#ifdef __cplusplus
}
#endif

#endif /* HEALTH_MON_H */
