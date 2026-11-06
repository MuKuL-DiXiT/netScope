/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "processor.h"

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(processor, CONFIG_LOG_DEFAULT_LEVEL);

/* Static k_msgq: fixed-size structs, zero dynamic allocation, 4-byte aligned */
K_MSGQ_DEFINE(sensor_msgq, sizeof(struct sensor_reading), CONFIG_SENSORHUB_QUEUE_DEPTH, 4);

/* Mutex protecting shared pipeline_stats across processor, logger, shell, health */
K_MUTEX_DEFINE(stats_mutex);

static struct pipeline_stats g_stats;

bool processor_validate_reading(enum sensor_id id, int32_t value_milli)
{
	switch (id) {
	case SENSOR_ID_TEMP:
		return (value_milli >= TEMP_MIN_MILLI) && (value_milli <= TEMP_MAX_MILLI);
	case SENSOR_ID_HUMIDITY:
		return (value_milli >= HUM_MIN_MILLI) && (value_milli <= HUM_MAX_MILLI);
	case SENSOR_ID_MOTION:
		return (value_milli >= MOTION_MIN_MILLI) && (value_milli <= MOTION_MAX_MILLI);
	default:
		return false;
	}
}

bool processor_check_alarm(enum sensor_id id, int32_t value_milli)
{
	switch (id) {
	case SENSOR_ID_TEMP:
		return value_milli >= TEMP_ALARM_MILLI;
	case SENSOR_ID_HUMIDITY:
		return value_milli >= HUM_ALARM_MILLI;
	case SENSOR_ID_MOTION:
		return value_milli >= MOTION_ALARM_MILLI;
	default:
		return false;
	}
}

static void update_moving_average(struct sensor_stats *st, int32_t value_milli)
{
	const uint32_t cap = CONFIG_SENSORHUB_MOVING_AVG_WINDOW;

	if (st->window_count < cap) {
		st->window_buf[st->window_idx] = value_milli;
		st->window_sum += value_milli;
		st->window_count++;
	} else {
		st->window_sum -= st->window_buf[st->window_idx];
		st->window_buf[st->window_idx] = value_milli;
		st->window_sum += value_milli;
	}

	st->window_idx = (st->window_idx + 1U) % cap;
	st->moving_avg_milli = (int32_t)(st->window_sum / (int64_t)st->window_count);
}

bool processor_enqueue_reading(const struct sensor_reading *reading)
{
	if (reading == NULL) {
		return false;
	}

	/*
	 * Non-blocking put (K_NO_WAIT): producers never block on a full queue.
	 * Drop-newest policy prevents sensor threads from stalling each other.
	 */
	int ret = k_msgq_put(&sensor_msgq, reading, K_NO_WAIT);

	k_mutex_lock(&stats_mutex, K_FOREVER);
	if (ret == 0) {
		g_stats.total_enqueued++;
		uint32_t used = k_msgq_num_used_get(&sensor_msgq);

		if (used > g_stats.max_queue_depth) {
			g_stats.max_queue_depth = used;
		}
	} else {
		g_stats.total_dropped++;
	}
	k_mutex_unlock(&stats_mutex);

	return (ret == 0);
}

void processor_handle_reading(const struct sensor_reading *reading, uint64_t latency_us)
{
	if (reading == NULL || reading->sensor_id >= SENSOR_ID_COUNT) {
		return;
	}

	enum sensor_id id = (enum sensor_id)reading->sensor_id;

	k_mutex_lock(&stats_mutex, K_FOREVER);

	struct sensor_stats *st = &g_stats.sensors[id];

	g_stats.total_processed++;
	g_stats.last_latency_us = latency_us;
	g_stats.total_latency_us += latency_us;
	if (latency_us > g_stats.max_latency_us) {
		g_stats.max_latency_us = latency_us;
	}

	st->samples_produced++;
	st->last_raw_milli = reading->value_milli;
	st->last_heartbeat_ms = reading->timestamp_ms;

	if (!processor_validate_reading(id, reading->value_milli)) {
		st->samples_invalid++;
		LOG_WRN("[%s] Out-of-range reading: %d milli", sensor_id_to_str(id),
			reading->value_milli);
		k_mutex_unlock(&stats_mutex);
		return;
	}

	st->samples_valid++;

	/* Stuck-value detection (applicable to continuous analog sensors) */
	if (id != SENSOR_ID_MOTION && st->has_prev_valid &&
	    reading->value_milli == st->prev_valid_milli) {
		st->same_value_streak++;
		if (st->same_value_streak == STUCK_THRESHOLD_COUNT) {
			LOG_WRN("[%s] Stuck value detected (%d milli for %u samples)",
				sensor_id_to_str(id), reading->value_milli, STUCK_THRESHOLD_COUNT);
		}
	} else {
		st->same_value_streak = 1U;
	}
	st->prev_valid_milli = reading->value_milli;
	st->has_prev_valid = true;

	update_moving_average(st, reading->value_milli);

	if (processor_check_alarm(id, reading->value_milli)) {
		st->alarms_triggered++;
		LOG_INF("[%s] ALARM threshold crossed: %d milli (avg=%d milli)",
			sensor_id_to_str(id), reading->value_milli, st->moving_avg_milli);
	}

	k_mutex_unlock(&stats_mutex);
}

void processor_get_stats_snapshot(struct pipeline_stats *out_stats)
{
	if (out_stats == NULL) {
		return;
	}
	k_mutex_lock(&stats_mutex, K_FOREVER);
	*out_stats = g_stats;
	k_mutex_unlock(&stats_mutex);
}

void processor_reset_stats(void)
{
	k_msgq_purge(&sensor_msgq);

	k_mutex_lock(&stats_mutex, K_FOREVER);
	memset(&g_stats, 0, sizeof(g_stats));
	k_mutex_unlock(&stats_mutex);
}

void processor_set_fault_status(enum sensor_id id, enum fault_mode mode)
{
	if (id < SENSOR_ID_COUNT) {
		k_mutex_lock(&stats_mutex, K_FOREVER);
		g_stats.sensors[id].active_fault = mode;
		k_mutex_unlock(&stats_mutex);
	}
}

void processor_set_sensor_stalled(enum sensor_id id, bool stalled, int64_t last_hb_ms)
{
	if (id < SENSOR_ID_COUNT) {
		k_mutex_lock(&stats_mutex, K_FOREVER);
		if (stalled && !g_stats.sensors[id].stalled) {
			g_stats.watchdog_alerts++;
		}
		g_stats.sensors[id].stalled = stalled;
		g_stats.sensors[id].last_heartbeat_ms = last_hb_ms;
		k_mutex_unlock(&stats_mutex);
	}
}

uint32_t processor_queue_used(void)
{
	return k_msgq_num_used_get(&sensor_msgq);
}

#ifdef CONFIG_SENSORHUB_AUTO_START_THREADS

static void processor_thread_entry(void *p1, void *p2, void *p3)
{
	struct sensor_reading reading;

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	LOG_INF("Processor thread started (queue depth=%d, window=%d)",
		CONFIG_SENSORHUB_QUEUE_DEPTH, CONFIG_SENSORHUB_MOVING_AVG_WINDOW);

	while (true) {
		/* Block indefinitely until a reading arrives: zero busy-waiting */
		if (k_msgq_get(&sensor_msgq, &reading, K_FOREVER) == 0) {
			uint32_t delta_cyc = k_cycle_get_32() - reading.cycle_stamp;
			uint64_t latency_us = k_cyc_to_us_floor64(delta_cyc);

			processor_handle_reading(&reading, latency_us);
		}
	}
}

#define PROCESSOR_THREAD_STACK_SIZE 1536
#define PROCESSOR_THREAD_PRIO 3

K_THREAD_DEFINE(processor_tid, PROCESSOR_THREAD_STACK_SIZE, processor_thread_entry, NULL, NULL,
		NULL, PROCESSOR_THREAD_PRIO, 0, 0);

#endif /* CONFIG_SENSORHUB_AUTO_START_THREADS */
