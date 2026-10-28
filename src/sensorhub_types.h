/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Shared data types, constants, and bounds for the SensorHub pipeline.
 * All sensor values use fixed-point milli-units (e.g., 25000 = 25.000 C)
 * to avoid floating-point overhead on Cortex-M3 targets without an FPU.
 */

#ifndef SENSORHUB_TYPES_H
#define SENSORHUB_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Supported simulated sensor channels. */
enum sensor_id {
	SENSOR_ID_TEMP = 0,
	SENSOR_ID_HUMIDITY = 1,
	SENSOR_ID_MOTION = 2,
	SENSOR_ID_COUNT = 3
};

/** Fault injection modes selectable at runtime via shell or tests. */
enum fault_mode {
	FAULT_NONE = 0,
	FAULT_DROP_SAMPLE = 1,
	FAULT_OUT_OF_RANGE = 2,
	FAULT_STUCK_VALUE = 3,
	FAULT_STALL_THREAD = 4
};

/** Validation / alarm status attached to a reading. */
enum reading_status {
	READING_OK = 0,
	READING_OUT_OF_RANGE = 1,
	READING_STUCK = 2,
	READING_ALARM = 3
};

/**
 * Fixed-size message passed from sensor producer threads to the processor
 * thread via k_msgq. 4-byte aligned, no pointers or dynamic allocation.
 */
struct sensor_reading {
	int64_t timestamp_ms; /* k_uptime_get() when produced */
	uint32_t cycle_stamp; /* k_cycle_get_32() for latency measurement */
	int32_t value_milli;  /* Fixed-point milli-units */
	uint8_t sensor_id;    /* enum sensor_id */
	uint8_t status;	      /* enum reading_status */
	uint16_t reserved;    /* Explicit padding for 4-byte alignment */
};

/** Physical validity bounds and alarm thresholds (milli-units). */
#define TEMP_MIN_MILLI (-40000)	 /* -40.000 C */
#define TEMP_MAX_MILLI (125000)	 /* 125.000 C */
#define TEMP_ALARM_MILLI (32000) /*  32.000 C high-temp alarm */

#define HUM_MIN_MILLI (0)	/*   0.000 %RH */
#define HUM_MAX_MILLI (100000)	/* 100.000 %RH */
#define HUM_ALARM_MILLI (80000) /*  80.000 %RH high-humidity alarm */

#define MOTION_MIN_MILLI (0)	  /*   0 = idle */
#define MOTION_MAX_MILLI (1000)	  /*   1000 = motion detected */
#define MOTION_ALARM_MILLI (1000) /*   1000 = motion event */

/** Number of identical consecutive samples before flagging a stuck sensor. */
#define STUCK_THRESHOLD_COUNT 5U

/** Per-sensor runtime metrics and moving-average state. */
struct sensor_stats {
	uint32_t samples_produced;
	uint32_t samples_valid;
	uint32_t samples_invalid;
	uint32_t alarms_triggered;
	int32_t last_raw_milli;
	int32_t moving_avg_milli;
	uint32_t same_value_streak;
	int32_t prev_valid_milli;
	bool has_prev_valid;
	bool stalled;
	enum fault_mode active_fault;
	int64_t last_heartbeat_ms;

	/* Ring buffer for O(1) moving average without dynamic allocation */
	int32_t window_buf[CONFIG_SENSORHUB_MOVING_AVG_WINDOW];
	uint32_t window_idx;
	uint32_t window_count;
	int64_t window_sum;
};

/** Global pipeline statistics protected by stats_mutex. */
struct pipeline_stats {
	uint32_t total_enqueued;
	uint32_t total_processed;
	uint32_t total_dropped;
	uint32_t max_queue_depth;
	uint64_t last_latency_us;
	uint64_t max_latency_us;
	uint64_t total_latency_us;
	uint32_t watchdog_alerts;
	struct sensor_stats sensors[SENSOR_ID_COUNT];
};

const char *sensor_id_to_str(enum sensor_id id);
const char *fault_mode_to_str(enum fault_mode mode);
bool parse_sensor_id(const char *name, enum sensor_id *out_id);
bool parse_fault_mode(const char *name, enum fault_mode *out_mode);

#ifdef __cplusplus
}
#endif

#endif /* SENSORHUB_TYPES_H */
