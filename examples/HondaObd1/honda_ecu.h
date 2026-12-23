/**
 * @file honda_ecu.h
 * @brief Memory-read frames of the Honda 3-pin diagnostic connector, without hardware.
 * @details Facts from the ArduinoHondaOBD project; not yet checked on a car.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

namespace honda {
constexpr uint8_t WAKE[] = {0x68, 0x6A, 0xF5, 0xAF, 0xBF, 0xB3, 0xB2, 0xC1, 0xDB, 0xB3, 0xE9};
constexpr uint8_t BLOCK = 16, REQUEST_BYTES = 5, REPLY_BYTES = BLOCK + 3;
constexpr uint8_t ENGINE = 0x00, SENSORS = 0x10;	/**< Start addresses of the two blocks. */

/** @brief Byte that makes a whole frame add up to zero. */
inline uint8_t checksum(const uint8_t *bytes, size_t size) {
	uint8_t sum = 0;
	for (size_t i = 0; i < size; ++i) { sum = uint8_t(sum + bytes[i]); }
	return uint8_t(-sum);
}

/** @brief Build a read of 16 bytes. 0x20 only reads; other commands, such as 0x21 (ECU reset), are never built. */
inline void request(uint8_t address, uint8_t (&out)[REQUEST_BYTES]) {
	out[0] = 0x20; out[1] = REQUEST_BYTES; out[2] = address; out[3] = BLOCK; out[4] = checksum(out, 4);
}

/** @brief Check a reply: 0x00, its size, 16 data bytes, checksum. */
inline bool valid(const uint8_t *reply, size_t size) {
	return size == REPLY_BYTES && reply[0] == 0 && reply[1] == REPLY_BYTES && !checksum(reply, size);
}

/** @brief Engine speed on OBD1 ECUs. @param d Data of the ENGINE block. @return rpm, 0 when stopped, NAN if implausible. */
inline float rpm(const uint8_t *d) {
	const uint16_t period = uint16_t(d[0] << 8 | d[1]);
	if (period == 0xFFFF) { return 0; }
	const float v = 1875000.0f / (period + 1.0f);
	return v > 12000 ? NAN : v;
}
inline float speed(const uint8_t *d) { return d[2]; }	/**< ENGINE block, km/h. */
inline float temperature(uint8_t raw) {	/**< Thermistor curve, °C. */
	const double r = raw;
	return float(155.04149 + r * (-3.0414878 + r * (0.03952185 + r * (-0.00029383913 + r * (0.0000010792568 - r * 0.0000000015618437)))));
}
inline float coolant(const uint8_t *d) { return temperature(d[0]); }	/**< SENSORS block, °C. */
inline float intake(const uint8_t *d) { return temperature(d[1]); }	/**< SENSORS block, °C. */
inline float manifold(const uint8_t *d) { return (d[2] * 0.716f - 5) * 10; }	/**< SENSORS block, hPa. */
inline float throttle(const uint8_t *d) { return (d[4] - 24) / 2.0f; }	/**< SENSORS block, %. */
inline float battery(const uint8_t *d) { return d[7] / 10.45f; }	/**< SENSORS block, V. */

/** @brief Pretend ECU: a complete reply of a warm engine whose speed rises and falls. */
inline void simulated(uint8_t address, uint32_t now, uint8_t (&out)[REPLY_BYTES]) {
	for (uint8_t &b : out) { b = 0; }
	out[1] = REPLY_BYTES;
	if (address == ENGINE) {
		const uint16_t period = uint16_t(1875000 / (850 + now / 4 % 3000));
		out[2] = uint8_t(period >> 8); out[3] = uint8_t(period); out[4] = 50;
	} else { out[2] = 30; out[3] = 110; out[4] = 50; out[6] = 40; out[9] = 146; }
	out[REPLY_BYTES - 1] = checksum(out, REPLY_BYTES - 1);
}
}
