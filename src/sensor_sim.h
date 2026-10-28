/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Simulated sensor producers (temperature, humidity, motion) with
 * deterministic xorshift32 noise and runtime fault injection.
 */

#ifndef SENSOR_SIM_H
#define SENSOR_SIM_H

#include "sensorhub_types.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Deterministic xorshift32 PRNG step.
 * Exposed for unit testing reproducibility.
 */
uint32_t sensor_sim_xorshift32(uint32_t *state);

/**
 * Generate one simulated reading in milli-units.
 *
 * @param id         Sensor channel.
 * @param rng_state  Per-sensor PRNG state (updated in place).
 * @param fault      Active fault injection mode.
 * @param last_val   Previous value (used for FAULT_STUCK_VALUE).
 * @param emit       Set to false if FAULT_DROP_SAMPLE suppresses emission.
 * @return           Simulated value in milli-units.
 */
int32_t sensor_sim_generate_value(enum sensor_id id, uint32_t *rng_state, enum fault_mode fault,
				  int32_t last_val, bool *emit);

/** Set/get fault injection mode for a sensor (thread-safe). */
void sensor_sim_set_fault(enum sensor_id id, enum fault_mode mode);
enum fault_mode sensor_sim_get_fault(enum sensor_id id);

/** Reset all fault injection modes to FAULT_NONE. */
void sensor_sim_reset_faults(void);

/** Record/read per-sensor heartbeat timestamps (thread-safe). */
void sensor_sim_record_heartbeat(enum sensor_id id, int64_t now_ms);
int64_t sensor_sim_get_heartbeat_ms(enum sensor_id id);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_SIM_H */
