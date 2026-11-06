/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Message-queue consumer, validation, moving-average filter, threshold
 * alarm evaluation, and mutex-protected pipeline statistics.
 */

#ifndef PROCESSOR_H
#define PROCESSOR_H

#include "sensorhub_types.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Enqueue a sensor reading into the k_msgq (non-blocking, K_NO_WAIT).
 * If the queue is full, increments total_dropped and returns false.
 */
bool processor_enqueue_reading(const struct sensor_reading *reading);

/**
 * Validate a reading against physical sensor bounds.
 * Pure function exposed for unit testing.
 */
bool processor_validate_reading(enum sensor_id id, int32_t value_milli);

/**
 * Check if a valid reading triggers a threshold alarm.
 * Pure function exposed for unit testing.
 */
bool processor_check_alarm(enum sensor_id id, int32_t value_milli);

/**
 * Process a single reading: validate, detect stuck values, update moving
 * average, evaluate alarms, and record latency.
 * Exposed for unit/integration testing without needing background threads.
 */
void processor_handle_reading(const struct sensor_reading *reading, uint64_t latency_us);

/** Copy a consistent snapshot of pipeline statistics under stats_mutex. */
void processor_get_stats_snapshot(struct pipeline_stats *out_stats);

/** Reset all statistics and purge any pending messages in the queue. */
void processor_reset_stats(void);

/** Update fault mode mirror in stats (called by sensor_sim_set_fault). */
void processor_set_fault_status(enum sensor_id id, enum fault_mode mode);

/** Update stalled flag and watchdog alert count (called by health_mon). */
void processor_set_sensor_stalled(enum sensor_id id, bool stalled, int64_t last_hb_ms);

/** Current queue depth and capacity helpers. */
uint32_t processor_queue_used(void);

#ifdef __cplusplus
}
#endif

#endif /* PROCESSOR_H */
