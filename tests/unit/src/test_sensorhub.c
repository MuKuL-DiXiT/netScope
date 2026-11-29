/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Ztest unit & integration tests for SensorHub:
 *   1. Range validation & alarm thresholds
 *   2. Moving average ring-buffer calculation
 *   3. Queue overflow & dropped-message accounting
 *   4. Fault injection modes (drop, out-of-range, stuck, deterministic PRNG)
 *   5. Watchdog / health monitor stall detection & recovery
 */

#include <zephyr/ztest.h>

#include "health_mon.h"
#include "processor.h"
#include "sensor_sim.h"
#include "sensorhub_types.h"

static void setup_test(void *fixture)
{
	ARG_UNUSED(fixture);
	sensor_sim_reset_faults();
	processor_reset_stats();
	for (int i = 0; i < SENSOR_ID_COUNT; i++) {
		sensor_sim_record_heartbeat((enum sensor_id)i, 0);
	}
}

ZTEST_SUITE(sensorhub_suite, NULL, NULL, setup_test, NULL, NULL);

ZTEST(sensorhub_suite, test_validation_and_alarms)
{
	/* Temperature bounds: [-40000, 125000], alarm >= 32000 */
	zassert_true(processor_validate_reading(SENSOR_ID_TEMP, 25000), "25C should be valid");
	zassert_true(processor_validate_reading(SENSOR_ID_TEMP, TEMP_MIN_MILLI), "min C valid");
	zassert_true(processor_validate_reading(SENSOR_ID_TEMP, TEMP_MAX_MILLI), "max C valid");
	zassert_false(processor_validate_reading(SENSOR_ID_TEMP, -40001), "below min invalid");
	zassert_false(processor_validate_reading(SENSOR_ID_TEMP, 200000), "above max invalid");

	zassert_false(processor_check_alarm(SENSOR_ID_TEMP, 31999), "below temp alarm");
	zassert_true(processor_check_alarm(SENSOR_ID_TEMP, 32000), "at temp alarm");

	/* Humidity bounds: [0, 100000], alarm >= 80000 */
	zassert_true(processor_validate_reading(SENSOR_ID_HUMIDITY, 50000), "50% valid");
	zassert_false(processor_validate_reading(SENSOR_ID_HUMIDITY, -1), "-0.001% invalid");
	zassert_false(processor_validate_reading(SENSOR_ID_HUMIDITY, 100001), "100.001% invalid");
	zassert_true(processor_check_alarm(SENSOR_ID_HUMIDITY, 80000), "at hum alarm");

	/* Motion bounds: [0, 1000], alarm >= 1000 */
	zassert_true(processor_validate_reading(SENSOR_ID_MOTION, 0), "0 motion valid");
	zassert_true(processor_validate_reading(SENSOR_ID_MOTION, 1000), "1000 motion valid");
	zassert_false(processor_validate_reading(SENSOR_ID_MOTION, -500),
		      "negative motion invalid");
	zassert_true(processor_check_alarm(SENSOR_ID_MOTION, 1000), "motion alarm");
}

ZTEST(sensorhub_suite, test_moving_average_window)
{
	/* Window size in prj.conf is 4 */
	const int32_t samples[] = {20000, 22000, 24000, 26000, 28000};
	struct pipeline_stats stats;

	for (size_t i = 0; i < ARRAY_SIZE(samples); i++) {
		struct sensor_reading r = {
		    .timestamp_ms = (int64_t)(i + 1U) * 100,
		    .cycle_stamp = 100U,
		    .value_milli = samples[i],
		    .sensor_id = SENSOR_ID_TEMP,
		    .status = READING_OK,
		};
		processor_handle_reading(&r, 50ULL);
	}

	processor_get_stats_snapshot(&stats);
	/* Last 4 samples: (22000 + 24000 + 26000 + 28000) / 4 = 25000 */
	zassert_equal(stats.sensors[SENSOR_ID_TEMP].samples_valid, 5U, "5 valid samples");
	zassert_equal(stats.sensors[SENSOR_ID_TEMP].moving_avg_milli, 25000,
		      "moving avg should be 25000, got %d",
		      stats.sensors[SENSOR_ID_TEMP].moving_avg_milli);
}

ZTEST(sensorhub_suite, test_queue_overflow_drop_policy)
{
	struct pipeline_stats stats;
	struct sensor_reading r = {
	    .timestamp_ms = 100,
	    .cycle_stamp = 10,
	    .value_milli = 23000,
	    .sensor_id = SENSOR_ID_TEMP,
	    .status = READING_OK,
	};

	/* Queue depth in tests/unit/prj.conf is 8 */
	for (int i = 0; i < CONFIG_SENSORHUB_QUEUE_DEPTH; i++) {
		zassert_true(processor_enqueue_reading(&r), "enqueue %d should succeed", i);
	}

	/* Next 3 puts must fail cleanly and increment dropped counter */
	for (int i = 0; i < 3; i++) {
		zassert_false(processor_enqueue_reading(&r), "overflow %d should drop", i);
	}

	processor_get_stats_snapshot(&stats);
	zassert_equal(stats.total_enqueued, (uint32_t)CONFIG_SENSORHUB_QUEUE_DEPTH,
		      "enqueued count mismatch");
	zassert_equal(stats.total_dropped, 3U, "dropped count should be 3");
	zassert_equal(stats.max_queue_depth, (uint32_t)CONFIG_SENSORHUB_QUEUE_DEPTH,
		      "max queue depth should equal capacity");
}

ZTEST(sensorhub_suite, test_fault_injection_modes)
{
	uint32_t rng_a = 42U;
	uint32_t rng_b = 42U;
	bool emit = true;

	/* Deterministic PRNG produces identical sequence for identical seed */
	int32_t v1 = sensor_sim_generate_value(SENSOR_ID_TEMP, &rng_a, FAULT_NONE, 24000, &emit);
	int32_t v2 = sensor_sim_generate_value(SENSOR_ID_TEMP, &rng_b, FAULT_NONE, 24000, &emit);
	zassert_true(emit, "normal mode should emit");
	zassert_equal(v1, v2, "PRNG should be deterministic");

	/* Drop mode suppresses emission */
	(void)sensor_sim_generate_value(SENSOR_ID_TEMP, &rng_a, FAULT_DROP_SAMPLE, v1, &emit);
	zassert_false(emit, "FAULT_DROP_SAMPLE should set emit=false");

	/* Stuck mode repeats last_val */
	int32_t stuck =
	    sensor_sim_generate_value(SENSOR_ID_TEMP, &rng_a, FAULT_STUCK_VALUE, 24567, &emit);
	zassert_true(emit, "stuck mode should emit");
	zassert_equal(stuck, 24567, "stuck mode must repeat last_val");

	/* Out-of-range mode fails processor validation */
	int32_t oor =
	    sensor_sim_generate_value(SENSOR_ID_TEMP, &rng_a, FAULT_OUT_OF_RANGE, v1, &emit);
	zassert_true(emit, "out-of-range mode should emit");
	zassert_false(processor_validate_reading(SENSOR_ID_TEMP, oor),
		      "out-of-range value must fail validation");

	struct sensor_reading r = {
	    .timestamp_ms = 200,
	    .cycle_stamp = 20,
	    .value_milli = oor,
	    .sensor_id = SENSOR_ID_TEMP,
	    .status = READING_OK,
	};
	processor_handle_reading(&r, 10ULL);

	struct pipeline_stats stats;

	processor_get_stats_snapshot(&stats);
	zassert_equal(stats.sensors[SENSOR_ID_TEMP].samples_invalid, 1U,
		      "invalid counter should increment");
}

ZTEST(sensorhub_suite, test_watchdog_stall_detection)
{
	struct pipeline_stats stats;

	/* Record heartbeats at t=1000 ms for all sensors */
	sensor_sim_record_heartbeat(SENSOR_ID_TEMP, 1000);
	sensor_sim_record_heartbeat(SENSOR_ID_HUMIDITY, 1000);
	sensor_sim_record_heartbeat(SENSOR_ID_MOTION, 1000);

	/* At t=1500 ms (500 ms elapsed < 1000 ms timeout), none stalled */
	uint32_t mask = health_mon_check_all(1500, CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS);
	zassert_equal(mask, 0U, "no sensor should be stalled at t=1500");

	/* Update HUMIDITY and MOTION at t=2000, leave TEMP at t=1000 */
	sensor_sim_record_heartbeat(SENSOR_ID_HUMIDITY, 2000);
	sensor_sim_record_heartbeat(SENSOR_ID_MOTION, 2000);

	/* At t=2500 ms, TEMP elapsed=1500 ms > 1000 ms timeout */
	mask = health_mon_check_all(2500, CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS);
	zassert_equal(mask, (1U << SENSOR_ID_TEMP), "only TEMP should be stalled");

	processor_get_stats_snapshot(&stats);
	zassert_true(stats.sensors[SENSOR_ID_TEMP].stalled, "TEMP stalled flag must be true");
	zassert_false(stats.sensors[SENSOR_ID_HUMIDITY].stalled, "HUM must not be stalled");
	zassert_equal(stats.watchdog_alerts, 1U, "watchdog alert counter should be 1");

	/* Recovery: TEMP sends heartbeat at t=2600 */
	sensor_sim_record_heartbeat(SENSOR_ID_TEMP, 2600);
	mask = health_mon_check_all(2700, CONFIG_SENSORHUB_WATCHDOG_TIMEOUT_MS);
	zassert_equal(mask, 0U, "TEMP should recover after heartbeat");
}
