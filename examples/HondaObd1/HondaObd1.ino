/**
 * @file HondaObd1.ino
 * @brief OBD1 Honda / Acura (about 1992-1995) through the 3-pin diagnostic connector.
 * @details Starts with a simulated ECU. NOT tested on a car: read "Reading a car" in the README first.
 *
 * One 5 V data line that rests HIGH, through a BSS138 level shifter:
 *   car data -> HV1; LV1 -> GPIO10 and GPIO4 together; HV -> 5 V; LV -> 3.3 V; GND -> car ground
 * The 3-pin connector also carries 12 V: find it with a multimeter and keep it off the C3.
 * It is not the 2-pin service connector, which only shows trouble codes.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>
#include <esp_private/gpio.h>
#include "honda_ecu.h"

constexpr bool SIMULATE = true;	// Set to false when the wiring is ready.
constexpr uint8_t DATA_OUT = 10, DATA_IN = 4;
constexpr uint32_t REPLY_MS = 100;

Obbo node("HONDA");
uint8_t engine[honda::REPLY_BYTES], sensors[honda::REPLY_BYTES];
bool answering = false;

/** @brief Read one block. @param address Block start. @param reply Filled with the frame. @return Valid reply. */
bool ask(uint8_t address, uint8_t (&reply)[honda::REPLY_BYTES]) {
	if (SIMULATE) { honda::simulated(address, millis(), reply); return honda::valid(reply, sizeof(reply)); }
	while (Serial1.available()) { Serial1.read(); }
	uint8_t out[honda::REQUEST_BYTES], echo[honda::REQUEST_BYTES];
	honda::request(address, out);
	Serial1.write(out, sizeof(out));
	// On a single wire the C3 hears its own request first.
	if (Serial1.readBytes(echo, sizeof(echo)) != sizeof(echo) || memcmp(echo, out, sizeof(out))) { return false; }
	return honda::valid(reply, Serial1.readBytes(reply, sizeof(reply)));
}

void wake() {
	if (SIMULATE) { return; }
	Serial1.write(honda::WAKE, sizeof(honda::WAKE));
	Serial1.flush();
}

/** @brief The first reading asks for both blocks; the others use the same data. */
float rpm() {
	answering = ask(honda::ENGINE, engine) && ask(honda::SENSORS, sensors);
	if (!answering) { wake(); return NAN; }	// The ECU needs about 300 ms, so the next reading tries again.
	return honda::rpm(engine + 2);
}
float from(float (*convert)(const uint8_t *), const uint8_t *frame) { return answering ? convert(frame + 2) : NAN; }

void setup() {
	Serial.begin(115200);
	Serial1.begin(9600, SERIAL_8N1, DATA_IN, DATA_OUT);
	gpio_od_enable(gpio_num_t(DATA_OUT));	// Only pull the shared line low; the shifter pulls it high.
	Serial1.setTimeout(REPLY_MS);
	wake();
	node.add(LinkKind::Generic, rpm);
	node.add(LinkKind::Generic, [] { return from(honda::speed, engine); });
	node.add(LinkKind::Temperature, [] { return from(honda::coolant, sensors); });
	node.add(LinkKind::Temperature, [] { return from(honda::intake, sensors); });
	node.add(LinkKind::Pressure, [] { return from(honda::manifold, sensors); });
	node.add(LinkKind::Generic, [] { return from(honda::throttle, sensors); });
	node.add(LinkKind::Voltage, [] { return from(honda::battery, sensors); });
	node.debug(true);	// rpm, km/h, coolant, intake air, manifold pressure, throttle %, battery.
	if (SIMULATE) { Serial.println("SIMULATED ECU: these values are not real"); }
	if (!node.begin()) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
