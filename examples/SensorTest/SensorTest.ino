/**
 * @file SensorTest.ino
 * @brief Test node: one made-up value per kind for the SENSORS page, plus a wiring check over USB.
 * @details Readings 1-7 are NOT real. Reading 8 is the voltage on GPIO3. Every five seconds
 * the USB output lists the voltages on GPIO0, 1, 3, 4 and the I2C devices on SDA GPIO6, SCL GPIO7.
 * An unconnected analog pin shows a random voltage.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <Obbo.h>
#include <Wire.h>

constexpr uint8_t ANALOG_PINS[] = {0, 1, 3, 4}, SDA_PIN = 6, SCL_PIN = 7;
constexpr uint32_t CHECK_MS = 5000;

Obbo node("TEST");
uint32_t checked_at = 0;

/** @brief Slow wave between two values, 20 seconds per cycle. */
float wave(float low, float high) { return low + (high - low) * (1 + sinf(millis() % 20000 * TWO_PI / 20000)) / 2; }

/** @brief Print what is really connected. */
void check_wiring() {
	Serial.print("PINS");
	for (const uint8_t pin : ANALOG_PINS) { Serial.printf("  GPIO%u=%.2fV", pin, analogReadMilliVolts(pin) / 1000.0f); }
	Serial.print("  I2C");
	int found = 0;
	for (uint8_t address = 0x08; address < 0x78; ++address) {
		Wire.beginTransmission(address);
		if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", address); ++found; }
	}
	Serial.println(found ? "" : " none");
}

void setup() {
	Serial.begin(115200);
	Wire.begin(SDA_PIN, SCL_PIN);
	Wire.setTimeOut(5);
	node.add(LinkKind::Temperature, [] { return wave(-10, 110); });
	node.add(LinkKind::Humidity, [] { return wave(0, 100); });
	node.add(LinkKind::Pressure, [] { return wave(950, 1050); });
	node.add(LinkKind::Distance, [] { return wave(0.05f, 4); });
	node.add(LinkKind::Voltage, [] { return wave(11, 14.8f); });
	node.add(LinkKind::Generic, [] { return wave(0, 7000); });
	node.add(LinkKind::Generic, [] { return millis() / 5000 % 2 ? NAN : 1.0f; });	// Five seconds on, five missing.
	node.add(LinkKind::Voltage, [] { return analogReadMilliVolts(3) / 1000.0f; });
	node.debug(true);
	Serial.println("TEST NODE: readings 1-7 are not real");
	if (!node.begin()) { Serial.println("Obbo: start failed"); }
}

void loop() {
	node.poll();
	if (millis() - checked_at >= CHECK_MS) { checked_at = millis(); check_wiring(); }
}
