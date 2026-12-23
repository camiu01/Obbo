/**
 * @file car_test.cpp
 * @brief Request frames and conversions of the car examples.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "../examples/EclipseObd1/dsm_ecu.h"
#include "../examples/Gauges52mm/sender.h"
#include "../examples/HondaObd1/honda_ecu.h"
#include "../examples/Obd2Can/obd2.h"
#include <assert.h>
#include <iostream>

static bool near(float a, float b, float margin = 0.1f) { return fabsf(a - b) <= margin; }

static void eclipse_checks() {
	assert(near(dsm::value(dsm::RPM, 128), 4000) && near(dsm::value(dsm::BATTERY, 170), 12.46f));
	assert(near(dsm::value(dsm::COOLANT, 0), 158) && near(dsm::value(dsm::COOLANT, 128), 21) && near(dsm::value(dsm::COOLANT, 255), -59));
	assert(near(dsm::value(dsm::COOLANT, 136), 18) && near(dsm::value(dsm::INTAKE, 128), 23));
	assert(near(dsm::value(dsm::THROTTLE, 255), 100) && near(dsm::value(dsm::TIMING, 20), 10) && isnan(dsm::value(0x99, 1)));
	for (int r = 0; r < 256; ++r) { assert(dsm::readable(uint8_t(r)) == (r < 0xC0)); }	// No actuator commands.
	for (uint8_t r : {dsm::RPM, dsm::COOLANT, dsm::INTAKE, dsm::BATTERY, dsm::THROTTLE, dsm::TIMING}) { assert(dsm::readable(r)); }
	for (int raw = 1; raw < 256; ++raw) { assert(dsm::value(dsm::COOLANT, uint8_t(raw)) <= dsm::value(dsm::COOLANT, uint8_t(raw - 1))); }
}

static void honda_checks() {
	uint8_t out[honda::REQUEST_BYTES], reply[honda::REPLY_BYTES];
	honda::request(honda::SENSORS, out);
	assert(out[0] == 0x20 && out[1] == 5 && out[2] == 0x10 && out[3] == 0x10 && out[4] == 0xBB);
	honda::simulated(honda::ENGINE, 0, reply);
	assert(honda::valid(reply, sizeof(reply)) && near(honda::rpm(reply + 2), 850, 2) && near(honda::speed(reply + 2), 50));
	assert(!honda::valid(reply, sizeof(reply) - 1));
	reply[5] ^= 1; assert(!honda::valid(reply, sizeof(reply)));
	honda::simulated(honda::SENSORS, 0, reply);
	assert(honda::valid(reply, sizeof(reply)) && near(honda::coolant(reply + 2), 92.4f, 1) && near(honda::intake(reply + 2), 40.4f, 1));
	assert(near(honda::manifold(reply + 2), 308) && near(honda::throttle(reply + 2), 8) && near(honda::battery(reply + 2), 13.97f));
	const uint8_t stopped[] = {0xFF, 0xFF}, absurd[] = {0, 10};
	assert(honda::rpm(stopped) == 0 && isnan(honda::rpm(absurd)));
}

static void obd2_checks() {
	uint8_t d[8];
	obd2::request(obd2::RPM, d);
	assert(d[0] == 2 && d[1] == 1 && d[2] == 0x0C && d[7] == 0x55);
	const uint8_t rpm[8] = {4, 0x41, 0x0C, 0x1A, 0xF8}, refused[8] = {3, 0x7F, 0x01, 0x12}, first[8] = {0x10, 0x41, 0x0C, 1, 1};
	assert(near(obd2::value(obd2::RPM, rpm, 8), 1726) && isnan(obd2::value(obd2::SPEED, rpm, 8)));
	assert(isnan(obd2::value(obd2::RPM, rpm, 4)) && isnan(obd2::value(obd2::RPM, rpm, 0)));
	assert(isnan(obd2::value(obd2::RPM, refused, 8)) && isnan(obd2::value(obd2::RPM, first, 8)));
	const uint8_t cold[8] = {3, 0x41, 0x05, 0};
	assert(near(obd2::value(obd2::COOLANT, cold, 8), -40) && near(obd2::value(obd2::COOLANT, cold, 4), -40));
	obd2::simulated(obd2::BATTERY, 0, d); assert(near(obd2::value(obd2::BATTERY, d, 8), 14.1f));
	obd2::simulated(obd2::THROTTLE, 0, d); assert(near(obd2::value(obd2::THROTTLE, d, 8), 15.7f));
	obd2::simulated(obd2::SPEED, 0, d); assert(near(obd2::value(obd2::SPEED, d, 8), 50));
}

static void gauge_checks() {
	const Sender oil = {0.5f, 0, 4.5f, 10, 0.25f, 4.75f}, falling = {0, 100, 5, 0, 0, 5}, wrong = {1, 0, 1, 5, 0, 5};
	assert(near(oil.value(0.5f), 0) && near(oil.value(2.5f), 5) && near(oil.value(4.5f), 10));
	assert(isnan(oil.value(0)) && isnan(oil.value(5)) && isnan(oil.value(NAN)) && isnan(wrong.value(1)));
	assert(near(falling.value(1), 80));
}

int main() {
	eclipse_checks(); honda_checks(); obd2_checks(); gauge_checks();
	std::cout << "cars: ok\n";
}
