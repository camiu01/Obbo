/**
 * @file EclipseObd1.ino
 * @brief 1990-1994 Mitsubishi Eclipse / Eagle Talon / Plymouth Laser through the 12-pin diagnostic port.
 * @details Starts with a simulated ECU. NOT tested on a car: read "Reading a car" in the README first.
 *
 * The data line rests LOW and is driven to 5 V, the opposite of a normal serial port:
 *   GPIO10 -> 74AHCT125 powered at 5 V -> 1N4148 (stripe towards the car) -> pin 1
 *   GPIO10 -> 10 kohm -> GND, so that nothing is sent while the board starts
 *   pin 1 -> 4.7 kohm -> GPIO4 -> 8.2 kohm -> GND (5 V becomes 3.2 V)
 *   pin 12 -> GND; pin 10 -> pin 12 enables the data line
 * Never connect pin 1 straight to the C3.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>
#include "dsm_ecu.h"

constexpr bool SIMULATE = true;	// Set to false when the wiring is ready.
constexpr uint8_t DATA_OUT = 10, DATA_IN = 4;
constexpr uint32_t REPLY_MS = 80;

Obbo node("ECLIPSE");
bool answering = false;

/** @brief Ask for one value. @param request Address. @return Converted value, or NAN without a valid reply. */
float ask(uint8_t request) {
	if (!dsm::readable(request)) { return NAN; }
	if (SIMULATE) { return dsm::value(request, dsm::simulated(request, millis())); }
	while (Serial1.available()) { Serial1.read(); }
	Serial1.write(request);
	uint8_t reply[2];	// The address comes back first, then the data.
	if (Serial1.readBytes(reply, 2) != 2 || reply[0] != request) { return NAN; }
	return dsm::value(request, reply[1]);
}

/** @brief The first reading also tells whether the ECU is there, so that the others do not wait in vain. */
float rpm() { const float v = ask(dsm::RPM); answering = !isnan(v); return v; }
float other(uint8_t request) { return answering ? ask(request) : NAN; }

void setup() {
	Serial.begin(115200);
	Serial1.begin(1953, SERIAL_8N1, DATA_IN, DATA_OUT, true);	// true: inverted levels.
	Serial1.setTimeout(REPLY_MS);
	node.add(LinkKind::Generic, rpm);
	node.add(LinkKind::Temperature, [] { return other(dsm::COOLANT); });
	node.add(LinkKind::Temperature, [] { return other(dsm::INTAKE); });
	node.add(LinkKind::Voltage, [] { return other(dsm::BATTERY); });
	node.add(LinkKind::Generic, [] { return other(dsm::THROTTLE); });
	node.add(LinkKind::Generic, [] { return other(dsm::TIMING); });
	node.debug(true);	// rpm, coolant, intake air, battery, throttle %, ignition advance.
	if (SIMULATE) { Serial.println("SIMULATED ECU: these values are not real"); }
	if (!node.begin()) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
