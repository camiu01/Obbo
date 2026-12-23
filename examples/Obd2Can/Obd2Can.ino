/**
 * @file Obd2Can.ino
 * @brief Cars with OBD-II over CAN and 11-bit addresses, through the 16-pin connector.
 * @details Starts with a simulated car. NOT tested on a car: read "Reading a car" in the README first.
 *
 *   SN65HVD230 module at 3.3 V: CTX -> GPIO10, CRX -> GPIO4, CANH -> pin 6, CANL -> pin 14
 *   pin 5 -> GND
 * Remove the module's 120 ohm resistor: the car already has its own.
 * It listens before asking, and asks only at the speed heard on the bus.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>
#include <driver/twai.h>
#include "obd2.h"

constexpr bool SIMULATE = true;	// Set to false when the wiring is ready.
constexpr gpio_num_t CAN_TX = GPIO_NUM_10, CAN_RX = GPIO_NUM_4;
constexpr uint32_t LISTEN_MS = 100, REPLY_MS = 60;

Obbo node("OBD2");
bool installed = false, answering = false;

void close_bus() {
	if (!installed) { return; }
	twai_stop(); twai_driver_uninstall();
	installed = false;
}

/** @brief Start the CAN controller. @param fast 500 instead of 250 kbit/s. @param mode Listen only, or normal. @return Started. */
bool open_bus(bool fast, twai_mode_t mode) {
	close_bus();
	const twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, mode);
	const twai_timing_config_t quick = TWAI_TIMING_CONFIG_500KBITS(), slow = TWAI_TIMING_CONFIG_250KBITS();
	twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
	if (mode == TWAI_MODE_NORMAL) {	// Keep only 0x7E8-0x7EF, so that car traffic does not fill the queue.
		filter.acceptance_code = obd2::FIRST_REPLY_ID << 21;
		filter.acceptance_mask = ~(0x7F8u << 21);
	}
	if (twai_driver_install(&general, fast ? &quick : &slow, &filter) != ESP_OK) { return false; }
	installed = true;
	return twai_start() == ESP_OK;
}

/** @brief Listen without touching the bus, then open it at the right speed. A wrong speed would disturb the car. */
bool find_bus() {
	bool silent = true;
	for (const bool fast : {true, false}) {
		if (!open_bus(fast, TWAI_MODE_LISTEN_ONLY)) { return false; }
		twai_message_t heard; twai_status_info_t info;
		if (twai_receive(&heard, pdMS_TO_TICKS(LISTEN_MS)) == ESP_OK) { return open_bus(fast, TWAI_MODE_NORMAL); }
		if (twai_get_status_info(&info) != ESP_OK || info.bus_error_count) { silent = false; }
	}
	if (silent) { return open_bus(true, TWAI_MODE_NORMAL); }	// Many cars keep the connector silent until asked.
	close_bus();
	return false;
}

/** @brief Ask for one value. @param pid Service 01 PID. @return Converted value, or NAN without a valid reply. */
float ask(uint8_t pid) {
	twai_message_t m = {};
	if (SIMULATE) { obd2::simulated(pid, millis(), m.data); return obd2::value(pid, m.data, 8); }
	m.identifier = obd2::ASK_ID; m.data_length_code = 8; m.ss = 1;	// Single shot: do not insist without an answer.
	obd2::request(pid, m.data);
	twai_clear_receive_queue();
	if (twai_transmit(&m, pdMS_TO_TICKS(10)) != ESP_OK) { return NAN; }
	const uint32_t start = millis();
	while (millis() - start < REPLY_MS) {
		if (twai_receive(&m, pdMS_TO_TICKS(10)) != ESP_OK || m.extd || m.rtr) { continue; }
		const float v = obd2::value(pid, m.data, m.data_length_code);
		if (!isnan(v)) { return v; }
	}
	return NAN;
}

/** @brief The first reading also tells whether the car answers; if not, the next one listens again. */
float rpm() {
	if (!SIMULATE && !answering && !find_bus()) { return NAN; }
	const float v = ask(obd2::RPM);
	answering = !isnan(v);
	if (!answering) { close_bus(); }
	return v;
}
float other(uint8_t pid) { return answering ? ask(pid) : NAN; }

void setup() {
	Serial.begin(115200);
	node.add(LinkKind::Generic, rpm);
	node.add(LinkKind::Generic, [] { return other(obd2::SPEED); });
	node.add(LinkKind::Temperature, [] { return other(obd2::COOLANT); });
	node.add(LinkKind::Temperature, [] { return other(obd2::INTAKE); });
	node.add(LinkKind::Generic, [] { return other(obd2::THROTTLE); });
	node.add(LinkKind::Voltage, [] { return other(obd2::BATTERY); });
	node.debug(true);	// rpm, km/h, coolant, intake air, throttle %, battery.
	if (SIMULATE) { Serial.println("SIMULATED CAR: these values are not real"); }
	if (!node.begin()) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
