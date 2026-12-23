/**
 * @file Gauges52mm.ino
 * @brief Oil pressure sender, wideband gauge with a 0-5 V output, and battery voltage.
 * @details NOT tested on a car. Wiring and limits are in docs/WIRING.md.
 *
 *   oil sender signal -> 15 kohm -> GPIO3 -> 10 kohm -> GND
 *   gauge 0-5 V output -> 15 kohm -> GPIO4 -> 10 kohm -> GND
 *   fused 12 V -> 100 kohm -> GPIO1 -> 15 kohm -> GND
 *   100 nF from each of the three pins to GND; all grounds together
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>
#include "sender.h"

constexpr uint8_t OIL = 3, WIDEBAND = 4, BATTERY = 1;
constexpr float DIVIDER_5V = 2.5f, DIVIDER_12V = 7.667f;	// (top + bottom) / bottom.

// Replace the numbers with the ones in YOUR manuals.
constexpr Sender OIL_BAR = {0.5f, 0, 4.5f, 10, 0.25f, 4.75f};	// 0.5 V = 0 bar, 4.5 V = 10 bar.
constexpr Sender AFR = {0, 10, 5, 20, 0.05f, 4.95f};	// Example scale: 0 V = 10:1, 5 V = 20:1.

Obbo node("GAUGES");

/** @brief Average a few samples. @param pin Analog pin, GPIO0-4. @param divider Ratio of the resistors. @return Volts before the divider. */
float volts(uint8_t pin, float divider) {
	uint32_t sum = 0;
	for (int i = 0; i < 16; ++i) { sum += analogReadMilliVolts(pin); }
	return sum / 16000.0f * divider;
}

void setup() {
	Serial.begin(115200);
	node.add(LinkKind::Pressure, [] { return OIL_BAR.value(volts(OIL, DIVIDER_5V)) * 1000; });	// Obbo wants hPa.
	node.add(LinkKind::Generic, [] { return AFR.value(volts(WIDEBAND, DIVIDER_5V)); });
	node.add(LinkKind::Voltage, [] { return volts(BATTERY, DIVIDER_12V); });
	node.debug(true);	// Oil pressure, air/fuel ratio, battery.
	if (!node.begin(200)) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
