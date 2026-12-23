/**
 * @file obd2.h
 * @brief OBD-II live data (service 01) in single CAN frames, without hardware.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <math.h>
#include <stdint.h>

namespace obd2 {
constexpr uint32_t ASK_ID = 0x7DF, FIRST_REPLY_ID = 0x7E8;	/**< Replies use 0x7E8-0x7EF. */
constexpr uint8_t COOLANT = 0x05, RPM = 0x0C, SPEED = 0x0D, INTAKE = 0x0F, THROTTLE = 0x11, BATTERY = 0x42;

/** @brief Build a request. Only service 01 is used: it reads and changes nothing. */
inline void request(uint8_t pid, uint8_t (&out)[8]) {
	for (uint8_t &b : out) { b = 0x55; }
	out[0] = 2; out[1] = 0x01; out[2] = pid;
}

/** @brief Decode a reply frame. @param pid PID that was asked. @param d Frame data. @param size Frame size. @return rpm, km/h, °C, % or V; NAN for another or short reply. */
inline float value(uint8_t pid, const uint8_t *d, uint8_t size) {
	const uint8_t wanted = pid == RPM || pid == BATTERY ? 4 : 3;
	if (size < 1 || size > 8 || d[0] > 7 || d[0] < wanted || size <= d[0] || d[1] != 0x41 || d[2] != pid) { return NAN; }
	switch (pid) {
		case RPM: return (d[3] * 256 + d[4]) / 4.0f;
		case BATTERY: return (d[3] * 256 + d[4]) / 1000.0f;
		case COOLANT: case INTAKE: return d[3] - 40.0f;
		case THROTTLE: return d[3] / 2.55f;
		case SPEED: return d[3];
		default: return NAN;
	}
}

/** @brief Pretend car: a reply frame of a warm engine whose speed rises and falls. */
inline void simulated(uint8_t pid, uint32_t now, uint8_t (&out)[8]) {
	uint16_t v = 0;
	switch (pid) {
		case RPM: v = uint16_t((850 + now / 4 % 3000) * 4); break;
		case BATTERY: v = 14100; break;
		case COOLANT: v = 130; break;
		case INTAKE: v = 65; break;
		case THROTTLE: v = 40; break;
		default: v = 50; break;
	}
	const bool two = pid == RPM || pid == BATTERY;
	for (uint8_t &b : out) { b = 0; }
	out[0] = two ? 4 : 3; out[1] = 0x41; out[2] = pid;
	out[3] = uint8_t(two ? v >> 8 : v); out[4] = uint8_t(two ? v : 0);
}
}
