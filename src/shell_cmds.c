/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Zephyr Shell commands for runtime inspection and fault injection:
 *   hub stats
 *   hub sensors
 *   hub fault <sensor> <mode>
 *   hub reset
 */

#include "processor.h"
#include "sensor_sim.h"
#include "sensorhub_types.h"

#include <stdlib.h>
#include <zephyr/kernel.h>
#ifdef CONFIG_THREAD_ANALYZER
#include <zephyr/debug/thread_analyzer.h>
#endif
#include <zephyr/shell/shell.h>

static void print_milli(const struct shell *sh, int32_t val, const char *unit)
{
	int32_t whole = val / 1000;
	int32_t frac = abs(val % 1000);

	shell_print(sh, "%d.%03d %s", whole, frac, unit);
}

static int cmd_hub_stats(const struct shell *sh, size_t argc, char **argv)
{
	struct pipeline_stats stats;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	processor_get_stats_snapshot(&stats);

	uint64_t avg_lat =
	    (stats.total_processed > 0U) ? (stats.total_latency_us / stats.total_processed) : 0ULL;

	shell_print(sh, "=== SensorHub Pipeline Statistics ===");
	shell_print(sh, "Enqueued:        %u", stats.total_enqueued);
	shell_print(sh, "Processed:       %u", stats.total_processed);
	shell_print(sh, "Dropped (full):  %u", stats.total_dropped);
	shell_print(sh, "Queue used/max:  %u / %u (cap=%d)", processor_queue_used(),
		    stats.max_queue_depth, CONFIG_SENSORHUB_QUEUE_DEPTH);
	shell_print(sh, "Latency (us):    last=%llu  avg=%llu  max=%llu",
		    (unsigned long long)stats.last_latency_us, (unsigned long long)avg_lat,
		    (unsigned long long)stats.max_latency_us);
	shell_print(sh, "Watchdog alerts: %u", stats.watchdog_alerts);

	return 0;
}

static int cmd_hub_sensors(const struct shell *sh, size_t argc, char **argv)
{
	struct pipeline_stats stats;

	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	processor_get_stats_snapshot(&stats);

	shell_print(sh, "=== SensorHub Channels ===");
	for (int i = 0; i < SENSOR_ID_COUNT; i++) {
		const struct sensor_stats *s = &stats.sensors[i];
		const char *name = sensor_id_to_str((enum sensor_id)i);
		const char *unit =
		    (i == SENSOR_ID_TEMP) ? "C" : ((i == SENSOR_ID_HUMIDITY) ? "%RH" : "evt");

		shell_fprintf(sh, SHELL_NORMAL,
			      "[%-6s] valid=%u invalid=%u alarms=%u fault=%-5s stalled=%s raw=",
			      name, s->samples_valid, s->samples_invalid, s->alarms_triggered,
			      fault_mode_to_str(s->active_fault), s->stalled ? "YES" : "no");
		shell_fprintf(sh, SHELL_NORMAL, "%d.%03d %s avg=%d.%03d %s\n",
			      s->last_raw_milli / 1000, abs(s->last_raw_milli % 1000), unit,
			      s->moving_avg_milli / 1000, abs(s->moving_avg_milli % 1000), unit);
	}

	ARG_UNUSED(print_milli);
	return 0;
}

static int cmd_hub_fault(const struct shell *sh, size_t argc, char **argv)
{
	enum sensor_id id;
	enum fault_mode mode;

	ARG_UNUSED(argc);

	if (!parse_sensor_id(argv[1], &id)) {
		shell_error(sh, "Invalid sensor '%s'. Use: temp | hum | motion", argv[1]);
		return -EINVAL;
	}

	if (!parse_fault_mode(argv[2], &mode)) {
		shell_error(sh, "Invalid fault '%s'. Use: none | drop | range | stuck | stall",
			    argv[2]);
		return -EINVAL;
	}

	sensor_sim_set_fault(id, mode);
	shell_print(sh, "Set fault on %s -> %s", sensor_id_to_str(id), fault_mode_to_str(mode));
	return 0;
}

static int cmd_hub_reset(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

	sensor_sim_reset_faults();
	processor_reset_stats();
	shell_print(sh, "SensorHub statistics and fault modes reset.");
	return 0;
}

static int cmd_hub_stacks(const struct shell *sh, size_t argc, char **argv)
{
	ARG_UNUSED(argc);
	ARG_UNUSED(argv);

#ifdef CONFIG_THREAD_ANALYZER
	shell_print(sh, "=== Thread Stack Usage ===");
	thread_analyzer_print(0);
#else
	shell_print(sh, "THREAD_ANALYZER is not supported on ARCH_POSIX (use qemu_cortex_m3).");
#endif
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(
    sub_hub, SHELL_CMD_ARG(stats, NULL, "Show pipeline statistics", cmd_hub_stats, 1, 0),
    SHELL_CMD_ARG(sensors, NULL, "Show per-sensor status", cmd_hub_sensors, 1, 0),
    SHELL_CMD_ARG(fault, NULL,
		  "Inject fault: hub fault <temp|hum|motion> <none|drop|range|stuck|stall>",
		  cmd_hub_fault, 3, 0),
    SHELL_CMD_ARG(reset, NULL, "Reset statistics and fault modes", cmd_hub_reset, 1, 0),
    SHELL_CMD_ARG(stacks, NULL, "Print thread stack usage via thread_analyzer", cmd_hub_stacks, 1,
		  0),
    SHELL_SUBCMD_SET_END);

SHELL_CMD_REGISTER(hub, &sub_hub, "SensorHub pipeline control & diagnostics", NULL);
