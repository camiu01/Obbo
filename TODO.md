# TODO

> Last reviewed: 2026-12-22

## Library

- [ ] **Pairing and encrypted readings** — Blocked: OTA bot needs its pairing screen and SENSORS page first. Then check pairing, restart and channel change on hardware.
- [ ] **HC-SR04 example** — Needs hardware: only compiled so far.
- [x] **Basic example on an ESP32-C3** — starts and prints readings over USB.

## Protocol

- [ ] **Detect drift** — compare `src/link_protocol.h` with the OTA bot copy in CI, once OTA bot `main` has the packet channel field.
