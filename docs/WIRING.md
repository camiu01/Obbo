# Wiring

How to connect sensors, 52 mm gauges and car ECUs to an ESP32-C3. The car circuits
follow the documentation linked here; **none has been tested on a car**.

[Rules](#rules) · [Pins](#pins) · [Common sensors](#common-sensors) · [52 mm gauges](#52-mm-gauges) · [Car ECUs](#car-ecus) · [Power in a car](#power-in-a-car)

## Rules

1. **A C3 pin accepts 3.3 V at most.** Car and 5 V signals need a divider or a converter.
2. **Connect the grounds together**: C3, sensor and gauge.
3. **Measure before connecting.** Check the voltage at the divider output with a multimeter.
   `examples/SensorTest` then shows what the C3 reads on each pin.
4. **Connect with the power off**, and test with the car parked.
5. Do not connect to airbag, ABS or ignition coil wires. Never rely on Obbo for safety.

## Pins

| Pins | Use |
| :--- | :--- |
| GPIO0, 1, 3, 4 | Analog and digital. Best for voltages. |
| GPIO5, 6, 7, 10 | Digital: I2C, 1-Wire, serial, CAN |
| GPIO2, 8, 9 | Avoid: they select the boot mode, and GPIO9 is the BOOT button |
| GPIO18, 19 | Avoid: USB |

The C3 measures up to about **2.5 V**, not 3.3 V. Read voltages with
`analogReadMilliVolts()`, and choose a divider that stays below that limit:

```text
signal ---[ TOP ]---+--- C3 analog pin
                    |
                    +---[ BOTTOM ]--- GND
                    |
                    +---[ 100 nF ]--- GND
```

| Signal | Top | Bottom | At the pin | Multiply by |
| :--- | :--- | :--- | :--- | :--- |
| 0–5 V | 15 kΩ | 10 kΩ | 2.0 V at 5 V | 2.5 |
| 12 V battery | 100 kΩ | 15 kΩ | 1.9 V at 14.4 V | 7.667 |

## Common sensors

| Sensor | Connection | Notes |
| :--- | :--- | :--- |
| DS18B20 (temperature) | 3.3 V, GND, data to GPIO5 | 4.7 kΩ from data to 3.3 V |
| BME280 (temperature, humidity, pressure) | 3.3 V, GND, SDA to GPIO6, SCL to GPIO7 | Call `Wire.begin(6, 7)`: the default I2C pins are GPIO8 and GPIO9 |
| NTC thermistor | 3.3 V → 10 kΩ → GPIO3 → NTC → GND | The formula depends on the NTC model |
| HC-SR04 (distance) | 5 V, GND, TRIG to GPIO5, ECHO → 10 kΩ → GPIO6 → 15 kΩ → GND | ECHO is 5 V. See `examples/Distance` |
| Switch or door contact | GPIO5 to GND | Use `INPUT_PULLUP`; never bring 12 V to the pin |

Start the sensor in `setup()` and return its value from the reading function. Return
`NAN` when the read fails. Some DS18B20 libraries wait up to 750 ms for each reading: turn
that wait off, or `loop()` stops for too long.

## 52 mm gauges

The size does not matter; what comes out of the gauge does.

| Gauge or sender | What to do |
| :--- | :--- |
| Gauge with a **0–5 V output** (many wideband AFR gauges) | Output → 15 kΩ / 10 kΩ divider → GPIO4 |
| **Three-wire sender**, 0.5–4.5 V (oil, fuel or boost pressure) | 5 V, GND, signal → 15 kΩ / 10 kΩ divider → GPIO3 |
| **Two-wire resistive sender** already used by a gauge | Do not tap it: the gauge powers it, and an extra load changes its reading. Fit a second sender |
| **Mechanical gauge** (oil or boost pipe) | It has no electrical signal. Add a T fitting and a three-wire sender |
| Gauge with only a serial or CAN output | Needs its own protocol; Obbo has no example for it |

```text
three-wire sender                         ESP32-C3
  5 V    <-------------------------------- 5V
  signal ---[15 kohm]---+----------------- GPIO3
                        +---[10 kohm]----- GND
                        +---[100 nF]------ GND
  GND    --------------------------------- GND
```

`examples/Gauges52mm` reads an oil pressure sender, a wideband output and the battery. Take
two points from each manual and put them in the sketch:

```cpp
// volts, value, volts, value, lowest and highest valid volts
constexpr Sender OIL_BAR = {0.5f, 0, 4.5f, 10, 0.25f, 4.75f};
```

A voltage outside the valid range means a broken or shorted wire, and gives `NAN`. The AFR
scale in the sketch is only an example: it changes between brands and models.

Power the sender from the same 5 V as the C3. If the gauge supplies its own sender,
use the gauge's output instead of its sender wire.

## Car ECUs

Try the examples with simulated values first, then set `SIMULATE` to `false`.

### Mitsubishi Eclipse 1990–1994, 12-pin port

The data line rests **low** and is driven to 5 V. A common BSS138 level shifter does not
work here, because it holds the line high.

```text
port seen from the front:   5  4  3        2  1
                           12 11 10  9  8  7  6

GPIO10 --+--[74AHCT125 at 5 V]--|>|--+------------ pin 1 (data)
         |                    1N4148 |
      [10 kohm]                  [4.7 kohm]
         |                           |
        GND                          +------------ GPIO4
                                     |
                                 [8.2 kohm]
                                     |
C3 GND ------------------------------+------------ pin 12 (ground)
                                                   pin 10 --- pin 12
```

- The diode stripe points to pin 1.
- On the 74AHCT125, connect the enable pin of the gate you use to GND, and the inputs of
  the unused gates to GND too.
- Pin 10 to ground enables the data line. Pins 1 and 10 must not already be connected to
  ground: check with a multimeter and the ignition off.

Sources: [MMCd-Go cable guide](https://github.com/kevin-buckham/MMCd-Go/blob/main/docs/1G-DSM-Cable.md)
and [ECMTuning](https://www.ecmtuning.com/wiki/diagport-12pin).

### Honda OBD1, 3-pin connector

One 5 V data line that rests high, so a BSS138 module works.

```text
car data ---- HV1 [BSS138] LV1 ---+--- GPIO10
                                  +--- GPIO4
5 V --------- HV          LV --------- 3.3 V
car ground -- GND         GND -------- GND
```

The connector also carries 12 V: find it first and keep it away from the C3. The 2-pin
service connector is a different one. Source:
[ArduinoHondaOBD](https://github.com/kerpz/ArduinoHondaOBD).

### OBD-II over CAN, 16-pin connector

```text
pin 6  (CAN high) --- CANH [SN65HVD230] CTX --- GPIO10
pin 14 (CAN low)  --- CANL              CRX --- GPIO4
pin 5  (ground)   --- GND               3V3 --- 3.3 V
```

Remove the 120 Ω resistor on the module, because the car already has its own. Pin 16 is
always at 12 V, also with the car off: do not use it to power a node that stays plugged in.

## Power in a car

- For tests, use a USB power bank.
- For permanent use, take 12 V from a **fused line that turns off with the ignition**, then an
  automotive 12 V to 5 V converter, then the 5V pin of the C3.
- A plain regulator is not enough: a car line has spikes well above 12 V.
- Do not connect USB and the 5V pin at the same time, unless the board separates them.
