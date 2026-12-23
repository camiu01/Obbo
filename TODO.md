# TODO

> Last reviewed: 2026-12-23

## Library

- [ ] **Several nodes, router channel change and the LCD board** — Needs hardware.
- [x] **Pairing, encrypted readings and restart** — work with one ESP32-C3 and the AMOLED OTA bot.
- [ ] **HC-SR04 example** — Needs hardware: only compiled so far.
- [ ] **Gauges52mm example** — Needs hardware: only compiled so far.
- [ ] **Car examples** — Needs a car: `EclipseObd1`, `HondaObd1` and `Obd2Can` only ran with simulated values.
- [x] **Basic example on an ESP32-C3** — starts and prints readings over USB.

## Protocol

- [ ] **Detect drift** — compare `src/link_protocol.h` with the OTA bot copy in CI, once OTA bot `main` has the packet channel field.
