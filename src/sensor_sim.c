/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "sensor_sim.h"
#include "processor.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(sensor_sim, CONFIG_LOG_DEFAULT_LEVEL);

/* Lock-free atomic state for fault modes and heartbeats */
static atomic_t sensor_faults[SENSOR_ID_COUNT];
static int64_t sensor_heartbeats_ms[SENSOR_ID_COUNT];
static struct k_spinlock hb_lock;

uint32_t sensor_sim_xorshift32(uint32_t *state)
{
	uint32_t x = *state;

	if (x == 0U) {
		x = 0x6D2B79F5U;
	}
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	*state = x;
	return x;
}

static int32_t baseline_for_sensor(enum sensor_id id)
{
	switch (id) {
	case SENSOR_ID_TEMP:
		return 24000; /* 24.000 C */
	case SENSOR_ID_HUMIDITY:
		return 52000; /* 52.000 %RH */
	case SENSOR_ID_MOTION:
		return 0;
	default:
		return 0;
	}
}

int32_t sensor_sim_generate_value(enum sensor_id id, uint32_t *rng_state, enum fault_mode fault,
				  int32_t last_val, bool *emit)
{
	uint32_t r = sensor_sim_xorshift32(rng_state);

	*emit = true;

	if (fault == FAULT_DROP_SAMPLE) {
		*emit = false;
		return last_val;
	}

	if (fault == FAULT_STUCK_VALUE) {
		return last_val;
	}

	if (fault == FAULT_OUT_OF_RANGE) {
		switch (id) {
		case SENSOR_ID_TEMP:
			return 200000; /* 200.000 C (> 125 C max) */
		case SENSOR_ID_HUMIDITY:
			return 150000; /* 150.000 %RH (> 100 % max) */
		case SENSOR_ID_MOTION:
			return -500; /* Invalid negative motion */
		default:
			return -1;
		}
	}

	switch (id) {
	case SENSOR_ID_TEMP: {
		/* 24.000 C +/- 2.500 C deterministic noise */
		int32_t noise = (int32_t)(r % 5001U) - 2500;
		return baseline_for_sensor(id) + noise;
	}
	case SENSOR_ID_HUMIDITY: {
		/* 52.000 %RH +/- 6.000 %RH deterministic noise */
		int32_t noise = (int32_t)(r % 12001U) - 6000;
		return baseline_for_sensor(id) + noise;
	}
	case SENSOR_ID_MOTION:
		/* ~15% probability of motion event (1000 milli-units) */
		return ((r % 100U) < 15U) ? 1000 : 0;
	default:
		return 0;
	}
}

void sensor_sim_set_fault(enum sensor_id id, enum fault_mode mode)
{
	if (id < SENSOR_ID_COUNT) {
		atomic_set(&sensor_faults[id], (atomic_val_t)mode);
		processor_set_fault_status(id, mode);
	}
}

enum fault_mode sensor_sim_get_fault(enum sensor_id id)
{
	if (id < SENSOR_ID_COUNT) {
		return (enum fault_mode)atomic_get(&sensor_faults[id]);
	}
	return FAULT_NONE;
}

void sensor_sim_reset_faults(void)
{
	for (int i = 0; i < SENSOR_ID_COUNT; i++) {
		sensor_sim_set_fault((enum sensor_id)i, FAULT_NONE);
	}
}

void sensor_sim_record_heartbeat(enum sensor_id id, int64_t now_ms)
{
	if (id < SENSOR_ID_COUNT) {
		k_spinlock_key_t key = k_spin_lock(&hb_lock);

		sensor_heartbeats_ms[id] = now_ms;
		k_spin_unlock(&hb_lock, key);
	}
}

int64_t sensor_sim_get_heartbeat_ms(enum sensor_id id)
{
	int64_t ts = 0;

	if (id < SENSOR_ID_COUNT) {
		k_spinlock_key_t key = k_spin_lock(&hb_lock);

		ts = sensor_heartbeats_ms[id];
		k_spin_unlock(&hb_lock, key);
	}
	return ts;
}

#ifdef CONFIG_SENSORHUB_AUTO_START_THREADS

static void sensor_thread_entry(void *p1, void *p2, void *p3)
{
	enum sensor_id id = (enum sensor_id)(uintptr_t)p1;
	int32_t period_ms = (int32_t)(intptr_t)p2;
	uint32_t rng_state = (uint32_t)CONFIG_SENSORHUB_PRNG_SEED + ((uint32_t)id * 7919U) + 1U;
	int32_t last_val = baseline_for_sensor(id);

	ARG_UNUSED(p3);

	sensor_sim_record_heartbeat(id, k_uptime_get());
	LOG_INF("Started %s sensor thread (period=%d ms)", sensor_id_to_str(id), period_ms);

	while (true) {
		enum fault_mode fault = sensor_sim_get_fault(id);

		if (fault == FAULT_STALL_THREAD) {
			/* Simulate a hung sensor thread: skip heartbeat and queue puts */
			k_sleep(K_MSEC(period_ms));
			continue;
		}

		int64_t now_ms = k_uptime_get();

		sensor_sim_record_heartbeat(id, now_ms);

		bool emit = true;
		int32_t val = sensor_sim_generate_value(id, &rng_state, fault, last_val, &emit);

		if (emit) {
			last_val = val;
			struct sensor_reading reading = {
			    .timestamp_ms = now_ms,
			    .cycle_stamp = k_cycle_get_32(),
			    .value_milli = val,
			    .sensor_id = (uint8_t)id,
			    .status = READING_OK,
			    .reserved = 0U,
			};
			processor_enqueue_reading(&reading);
		}

		k_sleep(K_MSEC(period_ms));
	}
}

#define SENSOR_THREAD_STACK_SIZE 1024
#define SENSOR_THREAD_PRIO 5

K_THREAD_DEFINE(temp_sensor_tid, SENSOR_THREAD_STACK_SIZE, sensor_thread_entry,
		(void *)(uintptr_t)SENSOR_ID_TEMP,
		(void *)(intptr_t)CONFIG_SENSORHUB_TEMP_PERIOD_MS, NULL, SENSOR_THREAD_PRIO, 0, 0);

K_THREAD_DEFINE(hum_sensor_tid, SENSOR_THREAD_STACK_SIZE, sensor_thread_entry,
		(void *)(uintptr_t)SENSOR_ID_HUMIDITY,
		(void *)(intptr_t)CONFIG_SENSORHUB_HUM_PERIOD_MS, NULL, SENSOR_THREAD_PRIO, 0, 0);

K_THREAD_DEFINE(motion_sensor_tid, SENSOR_THREAD_STACK_SIZE, sensor_thread_entry,
		(void *)(uintptr_t)SENSOR_ID_MOTION,
		(void *)(intptr_t)CONFIG_SENSORHUB_MOTION_PERIOD_MS, NULL, SENSOR_THREAD_PRIO, 0,
		0);

#endif /* CONFIG_SENSORHUB_AUTO_START_THREADS */
