/**
 * @file dsm_ecu.h
 * @brief One-byte OBD1 protocol of 1990-1994 Mitsubishi Eclipse / Talon / Laser ECUs, without hardware.
 * @details Facts from the MMCd-Go project; not yet checked on a car.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <math.h>
#include <stdint.h>

namespace dsm {
constexpr uint8_t TIMING = 0x06, COOLANT = 0x07, BATTERY = 0x14, THROTTLE = 0x17, RPM = 0x21, INTAKE = 0x3A;

/** @brief Requests from 0xC0 up erase codes or drive actuators, so they are never sent. */
constexpr bool readable(uint8_t request) { return request < 0xC0; }

/** @brief Interpolate a 17-point table, one point every 16 steps. */
inline float curve(const uint8_t (&table)[17], uint8_t raw, float offset) {
	const float a = table[raw / 16], b = table[raw / 16 + 1];
	return a - (raw % 16) * (a - b) / 16 - offset;
}

/** @brief Convert a reply. @param request Address that was asked. @param raw Data byte. @return rpm, °C, V, % or degrees; NAN if unknown. */
inline float value(uint8_t request, uint8_t raw) {
	static constexpr uint8_t WATER[17] = {238, 190, 160, 144, 132, 123, 115, 108, 101, 95, 88, 81, 73, 64, 51, 21, 21};
	static constexpr uint8_t AIR[17] = {244, 176, 145, 128, 116, 106, 98, 90, 83, 76, 69, 62, 53, 43, 29, 1, 1};
	switch (request) {
		case RPM: return raw * 31.25f;
		case COOLANT: return curve(WATER, raw, 80);
		case INTAKE: return curve(AIR, raw, 60);
		case BATTERY: return raw * 0.0733f;
		case THROTTLE: return raw / 2.55f;
		case TIMING: return raw - 10.0f;
		default: return NAN;
	}
}

/** @brief Pretend ECU: a warm engine whose speed rises and falls. @param request Address. @param now Milliseconds. @return Data byte. */
inline uint8_t simulated(uint8_t request, uint32_t now) {
	switch (request) {
		case RPM: return uint8_t(27 + now / 200 % 70);
		case COOLANT: return 50;
		case INTAKE: return 128;
		case BATTERY: return 190;
		case THROTTLE: return 30;
		default: return 20;
	}
}
}
