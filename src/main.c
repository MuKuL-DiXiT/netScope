/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * SensorHub entry point.
 * Background threads (3 sensors, processor, health monitor, reporter)
 * are statically defined via K_THREAD_DEFINE when
 * CONFIG_SENSORHUB_AUTO_START_THREADS=y.
 */

#include "sensorhub_types.h"
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(sensorhub_main, CONFIG_LOG_DEFAULT_LEVEL);

int main(void)
{
	LOG_INF("SensorHub v1.0.0 starting on %s (queue_depth=%d, avg_window=%d)", CONFIG_BOARD,
		CONFIG_SENSORHUB_QUEUE_DEPTH, CONFIG_SENSORHUB_MOVING_AVG_WINDOW);
	LOG_INF("Type 'hub stats', 'hub sensors', 'hub fault <s|m>', or 'hub reset'");
	return 0;
}
