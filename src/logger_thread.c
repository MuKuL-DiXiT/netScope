/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Periodic logger/reporting thread that prints a concise pipeline summary
 * via Zephyr's logging subsystem.
 */

#include "processor.h"
#include "sensorhub_types.h"

#include <stdlib.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(reporter, CONFIG_LOG_DEFAULT_LEVEL);

#ifdef CONFIG_SENSORHUB_AUTO_START_THREADS

static void reporter_thread_entry(void *p1, void *p2, void *p3)
{
	struct pipeline_stats stats;

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	LOG_INF("Reporter thread started (period=%d ms)", CONFIG_SENSORHUB_REPORT_PERIOD_MS);

	while (true) {
		k_sleep(K_MSEC(CONFIG_SENSORHUB_REPORT_PERIOD_MS));

		processor_get_stats_snapshot(&stats);

		uint64_t avg_lat = (stats.total_processed > 0U)
				       ? (stats.total_latency_us / stats.total_processed)
				       : 0ULL;

		LOG_INF("SUMMARY enq=%u proc=%u drop=%u qmax=%u/%d lat_avg=%llu us lat_max=%llu us "
			"wdt=%u",
			stats.total_enqueued, stats.total_processed, stats.total_dropped,
			stats.max_queue_depth, CONFIG_SENSORHUB_QUEUE_DEPTH,
			(unsigned long long)avg_lat, (unsigned long long)stats.max_latency_us,
			stats.watchdog_alerts);

		for (int i = 0; i < SENSOR_ID_COUNT; i++) {
			const struct sensor_stats *s = &stats.sensors[i];

			LOG_INF("  %-6s valid=%u inv=%u alm=%u avg=%d.%03d fault=%s%s",
				sensor_id_to_str((enum sensor_id)i), s->samples_valid,
				s->samples_invalid, s->alarms_triggered, s->moving_avg_milli / 1000,
				abs(s->moving_avg_milli % 1000), fault_mode_to_str(s->active_fault),
				s->stalled ? " [STALLED]" : "");
		}
	}
}

#define REPORTER_THREAD_STACK_SIZE 1280
#define REPORTER_THREAD_PRIO 7

K_THREAD_DEFINE(reporter_tid, REPORTER_THREAD_STACK_SIZE, reporter_thread_entry, NULL, NULL, NULL,
		REPORTER_THREAD_PRIO, 0, 0);

#endif /* CONFIG_SENSORHUB_AUTO_START_THREADS */
