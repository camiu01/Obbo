<div align="center">

# Obbo
### Turn an ESP32-C3 mini into a wireless sensor for OTA bot

[![License GPLv3](https://img.shields.io/badge/License_GPLv3-blue)](LICENSE)
![C++](https://img.shields.io/badge/C++-00599C?logo=cplusplus&logoColor=white)
![ESP32-C3](https://img.shields.io/badge/ESP32--C3-E7352C?logo=espressif&logoColor=white)

[What it does](#what-it-does) · [Getting started](#getting-started) · [Usage](#usage) · [Configuration](#configuration) · [How it works](#how-it-works) · [Limitations](#limitations) · [Development](#development) · [License](#license)

</div>

**Obbo** is an Arduino library for adding your own sensors to
[OTA bot](https://github.com/camiu01/OTA-Bot-Mochi). You write the function that reads
your sensor; Obbo handles the radio, channel search, pairing and encryption.

> **Requires OTA bot 1.15.0 or later**, which adds the SENSORS page. Without an OTA bot, a
> node prints its readings over USB, which is enough to build and check a sensor.

## What it does

- Sends up to eight readings per node over ESP-NOW, without a router.
- Finds OTA bot again after a restart or a router channel change.
- Pairs with a long press on BOOT and encrypts the readings.
- Prints readings over USB, so a sensor can be checked on its own.

## Getting started

You need:

- An ESP32-C3 board with a BOOT button on GPIO9, such as a C3 mini or SuperMini.
  Other ESP32 boards with Wi-Fi should work, but only the C3 build is checked.
- Arduino IDE with the **esp32** core by Espressif, 3.3 or later, or PlatformIO with
  platform `espressif32` 8.0.0.
- USB power. Obbo keeps the radio on and has no battery-saving mode.

### Arduino IDE

1. Put this repository in your Arduino `libraries` folder as `Obbo`, then restart the IDE.
2. Open **File → Examples → Obbo → Basic**. It sends the chip's own temperature, so it
   needs no wiring.
3. Select **ESP32C3 Dev Module** and set **USB CDC On Boot** to **Enabled**.
4. Upload, then open the serial monitor at 115200. An unpaired node prints a line such as
   `not paired: 31.200` every second.

### PlatformIO

1. Use this `platformio.ini`:

   ```ini
   [env:obbo]
   platform = espressif32 @ 8.0.0
   board = esp32-c3-devkitm-1
   framework = arduino
   monitor_speed = 115200
   build_flags =
     -DARDUINO_USB_MODE=1
     -DARDUINO_USB_CDC_ON_BOOT=1
   lib_deps = https://github.com/camiu01/Obbo.git
   ```

2. Copy `examples/Basic/Basic.ino` into `src/`. In a `.cpp` file, add
   `#include <Arduino.h>` at the top.
3. Run `pio run -t upload -t monitor`.

Platform 6.x ships an older ESP32 core and does not compile Obbo.

## Usage

Write a function that returns a `float`, then register it before `begin()`:

```cpp
#include <Obbo.h>

Obbo node("GREENHOUSE");

float soil() {
	const int raw = analogRead(3);
	return raw > 0 ? raw / 40.95f : NAN;	// NAN means "not available now".
}

void setup() {
	Serial.begin(115200);
	node.add(LinkKind::Humidity, soil);
	node.add(LinkKind::Temperature, [] { return temperatureRead(); });
	node.debug(true);
	if (!node.begin(2000)) { Serial.println("Obbo: start failed"); }
}

void loop() { node.poll(); }
```

Sensors that use a library work the same way: start the sensor in `setup()` and return
its value from the function. `examples/Distance` shows an HC-SR04 and a battery voltage;
`examples/Gauges52mm` reads oil pressure senders and gauges with a 0–5 V output.

`examples/SensorTest` sends one made-up value per kind, to try the SENSORS page. Every five
seconds it also prints the real voltages on the analog pins and the I2C devices it finds.

The [wiring guide](docs/WIRING.md) has the circuits for common sensors, 52 mm gauges and
car ECUs.

### Reading a car

Three examples read an engine ECU. They start with **simulated values**, so you can try
them on a bare C3; set `SIMULATE` to `false` once the wiring is ready.

| Example | Cars | Connection |
| :--- | :--- | :--- |
| `EclipseObd1` | 1990–1994 Mitsubishi Eclipse, Eagle Talon, Plymouth Laser | 12-pin port, 5 V line, 1953 baud |
| `HondaObd1` | OBD1 Honda and Acura, about 1992–1995 | 3-pin connector, 5 V line, 9600 baud |
| `Obd2Can` | OBD-II over CAN with 11-bit addresses | 16-pin connector, SN65HVD230 module |

**None of them has been tested on a car.** The two OBD1 protocols come from the
[MMCd-Go](https://github.com/kevin-buckham/MMCd-Go) and
[ArduinoHondaOBD](https://github.com/kerpz/ArduinoHondaOBD) projects. Not every Honda ECU
answers, and `Obd2Can` does not cover older OBD-II cars that use K-line or J1850, or cars
with 29-bit addresses.

The circuits are in the [wiring guide](docs/WIRING.md#car-ecus). Before connecting:

1. With the ignition off, find ground with a multimeter. With it on, find the 12 V pins
   and measure the data line.
2. Do not connect a car wire straight to the C3: the levels are 5 V or more.
3. Power the C3 from a power bank for the first tests. For permanent use, take power from
   a fused, ignition-switched line through an automotive converter.
4. Test with the car parked. The examples only read: they never clear codes or drive
   actuators.

Engine speed, road speed and percentages use `LinkKind::Generic`, so they have no unit.

### Pairing

1. On OTA bot, open **DRIVE TOOLS → SENSORS** and tap **ADD SENSOR**. The pairing window
   stays open for 30 seconds.
2. Hold BOOT on the node for 2 seconds. Press it only after the board has started:
   holding BOOT during reset enters upload mode.
3. Check the name and the last two address bytes on OTA bot, then tap **PAIR**.

The node saves that OTA bot and finds it again after a restart. To move the node to
another OTA bot, pair it again; if nobody answers within 30 seconds, the old pairing stays.

The encryption key travels in clear during those 30 seconds, so pair at home. It is
then stored unencrypted in the node's flash: anyone holding the board can read it.

### Troubleshooting

| Message or symptom | What to do |
| :--- | :--- |
| `Obbo: start failed` | Check the name length and that nothing else in the sketch controls Wi-Fi. |
| `not paired` | Follow [Pairing](#pairing). |
| `button released too early` | Hold BOOT for 2 seconds. |
| `sent`, but OTA bot shows NO DATA | OTA bot no longer knows this node. [Pair](#pairing) it again. |
| `searching` | OTA bot is out of range, off, or its page is closed. The node tries all 13 channels in under three seconds. |
| `--` instead of a value | Your function returned `NAN`. Check the wiring and the read. |
| Nothing on the serial monitor | Enable **USB CDC On Boot** (in PlatformIO, the two `build_flags` above) and upload again. |

## Configuration

| Call | Effect |
| :--- | :--- |
| `Obbo node(name, button = 9)` | Describes the node. The button connects its pin to ground. |
| `add(kind, function)` | Adds a reading. Returns `false` when eight are already present. |
| `begin(interval_ms = 1000)` | Starts the radio. Returns `false` on a bad name or a radio error. |
| `poll()` | Does all the work; call it from `loop()`. |
| `pair()` | Opens the 30-second pairing window. |
| `paired()`, `connected()` | An OTA bot is saved; it is in range and listening. |
| `debug(true)` | Prints readings and state over USB. |

### Kinds and units

The kind tells OTA bot which unit to show, so return the value in that unit.

| Kind | Unit |
| :--- | :--- |
| `LinkKind::Temperature` | °C |
| `LinkKind::Humidity` | % |
| `LinkKind::Pressure` | hPa |
| `LinkKind::Distance` | m |
| `LinkKind::Voltage` | V |
| `LinkKind::Generic` | None |

Values keep three decimals and must stay within about ±2,147,483.

## How it works

| File | Responsibility |
| :--- | :--- |
| `src/Obbo.h`, `src/Obbo.cpp` | Radio, pairing, button and saved owner |
| `src/obbo_core.h` | Readings and channel search, without hardware |
| `src/link_protocol.h` | Packet format shared with OTA bot |

`poll()` does everything from `loop()`; the radio callback only copies bytes into a queue.
A node that hears nothing for three seconds tries channels 1–13 for 200 ms each. It then
moves to the channel **written in the packet**, because a nearby sender is also heard on
wrong channels. The packet format is described in the
[OTA bot ESP-NOW plan](https://github.com/camiu01/OTA-Bot-Mochi/blob/main/docs/ESPNOW.md).

## Limitations

- Up to eight readings per node and six nodes per OTA bot.
- Names have 1 to 12 plain ASCII characters.
- The shortest interval is 100 ms; the default is one second.
- `loop()` must keep running. Avoid long `delay()` calls and slow sensor reads, or the
  node reacts late to the button and to channel changes.
- Pairing, encrypted readings and reconnection after a restart were checked with one
  ESP32-C3 and the AMOLED OTA bot. Several nodes at once, a router channel change and the
  LCD board were not. Open work is in [TODO](TODO.md).

### Wiring safety

- C3 pins accept **3.3 V at most**. A 5 V output, such as ECHO on an HC-SR04, needs a
  voltage divider.
- Avoid GPIO2, GPIO8 and GPIO9 for sensors, because they select the boot mode. GPIO18
  and GPIO19 are the USB port.
- Do not connect a node directly to a car's 12 V line. Use a suitable automotive
  converter, and never rely on Obbo for anything safety-related.

## Development

The logic without hardware has native tests, which need `g++` with C++17:

```sh
g++ -std=c++17 -Wall -Wextra -Werror tests/obbo_test.cpp -o obbo_test && ./obbo_test
g++ -std=c++17 -Wall -Wextra -Werror tests/car_test.cpp -o car_test && ./car_test
```

Compile an example without a board:

```sh
arduino-cli compile --fqbn "esp32:esp32:esp32c3:CDCOnBoot=cdc" --library . examples/Basic
```

`library.properties` (Arduino) and `library.json` (PlatformIO) both hold the version; change
them together.

`src/link_protocol.h` is a copy of `OTA-bot-Mochi/src/link/link_protocol.h` in the OTA bot
repository. Change it there first, then copy it here unchanged.

## License

[GPL-3.0-or-later](LICENSE).
