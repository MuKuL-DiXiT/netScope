/*
 * Copyright (c) 2026 SensorHub Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * String conversion and CLI argument parsing helpers for SensorHub types.
 */

#include "sensorhub_types.h"
#include <string.h>

const char *sensor_id_to_str(enum sensor_id id)
{
	switch (id) {
	case SENSOR_ID_TEMP:
		return "temp";
	case SENSOR_ID_HUMIDITY:
		return "hum";
	case SENSOR_ID_MOTION:
		return "motion";
	default:
		return "unknown";
	}
}

const char *fault_mode_to_str(enum fault_mode mode)
{
	switch (mode) {
	case FAULT_NONE:
		return "none";
	case FAULT_DROP_SAMPLE:
		return "drop";
	case FAULT_OUT_OF_RANGE:
		return "range";
	case FAULT_STUCK_VALUE:
		return "stuck";
	case FAULT_STALL_THREAD:
		return "stall";
	default:
		return "unknown";
	}
}

bool parse_sensor_id(const char *name, enum sensor_id *out_id)
{
	if (name == NULL || out_id == NULL) {
		return false;
	}
	if (strcmp(name, "temp") == 0) {
		*out_id = SENSOR_ID_TEMP;
		return true;
	}
	if (strcmp(name, "hum") == 0 || strcmp(name, "humidity") == 0) {
		*out_id = SENSOR_ID_HUMIDITY;
		return true;
	}
	if (strcmp(name, "motion") == 0) {
		*out_id = SENSOR_ID_MOTION;
		return true;
	}
	return false;
}

bool parse_fault_mode(const char *name, enum fault_mode *out_mode)
{
	if (name == NULL || out_mode == NULL) {
		return false;
	}
	if (strcmp(name, "none") == 0) {
		*out_mode = FAULT_NONE;
		return true;
	}
	if (strcmp(name, "drop") == 0) {
		*out_mode = FAULT_DROP_SAMPLE;
		return true;
	}
	if (strcmp(name, "range") == 0) {
		*out_mode = FAULT_OUT_OF_RANGE;
		return true;
	}
	if (strcmp(name, "stuck") == 0) {
		*out_mode = FAULT_STUCK_VALUE;
		return true;
	}
	if (strcmp(name, "stall") == 0) {
		*out_mode = FAULT_STALL_THREAD;
		return true;
	}
	return false;
}
