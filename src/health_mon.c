/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include "health_mon.h"
#include "processor.h"
#include "sensor_sim.h"

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(health_mon, CONFIG_LOG_DEFAULT_LEVEL);

bool health_mon_is_stalled(int64_t now_ms, int64_t last_heartbeat_ms, int64_t timeout_ms)
{
	if (last_heartbeat_ms <= 0) {
		return false;
	}
	return (now_ms - last_heartbeat_ms) > timeout_ms;
}

uint32_t health_mon_check_all(int64_t now_ms, int64_t timeout_ms)
{
	uint32_t stalled_mask = 0U;

	for (int i = 0; i < SENSOR_ID_COUNT; i++) {
		enum sensor_id id = (enum sensor_id)i;
		int64_t hb = sensor_sim_get_heartbeat_ms(id);
		bool stalled = health_mon_is_stalled(now_ms, hb, timeout_ms);

		processor_set_sensor_stalled(id, stalled, hb);
		if (stalled) {
			stalled_mask |= (1U << (uint32_t)i);
			LOG_ERR("WATCHDOG: %s sensor stalled (last heartbeat %lld ms ago)",
				sensor_id_to_str(id), (long long)(now_ms - hb));
		}
	}

	return stalled_mask;
}

#ifdef CONFIG_SENSORHUB_AUTO_START_THREADS

static void health_mon_thread_entry(void *p1, void *p2, void *p3)
{
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	LOG_INF("Health monitor started (timeout=%d ms, check=%d ms)",
		CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS, CONFIG_SENSORHUB_WATCHDOG_CHECK_MS);

	while (true) {
		k_sleep(K_MSEC(CONFIG_SENSORHUB_WATCHDOG_CHECK_MS));
		(void)health_mon_check_all(k_uptime_get(), CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS);
	}
}

#define HEALTH_THREAD_STACK_SIZE 1024
#define HEALTH_THREAD_PRIO 2

K_THREAD_DEFINE(health_mon_tid, HEALTH_THREAD_STACK_SIZE, health_mon_thread_entry, NULL, NULL, NULL,
		HEALTH_THREAD_PRIO, 0, 0);

#endif /* CONFIG_SENSORHUB_AUTO_START_THREADS */
