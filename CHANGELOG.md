# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [0.1.2] - 2026-12-23

### Fixed

- With `debug(true)` and the board connected to a computer without a serial monitor open, USB
  output blocked the node and OTA bot showed NO DATA. Unread messages are now dropped.

## [0.1.1] - 2026-12-23

### Added

- `SensorTest` example: made-up values for the SENSORS page and a wiring check over USB.
- USB message when BOOT is released too early to pair.

### Fixed

- Holding BOOT until the pairing ended started a second pairing, and the node sent nothing
  for 30 seconds.

## [0.1.0] - 2026-12-23

### Added

- Arduino library for ESP32-C3 sensor nodes: up to eight readings, channel search,
  pairing, encryption and USB output.
- `Basic` and `Distance` examples.
- PlatformIO support through `library.json`.
- `EclipseObd1`, `HondaObd1` and `Obd2Can` examples, with simulated values by default.
- `Gauges52mm` example and a wiring guide for sensors, 52 mm gauges and car ECUs.

[Unreleased]: https://github.com/camiu01/Obbo/compare/v0.1.2...HEAD
[0.1.2]: https://github.com/camiu01/Obbo/compare/v0.1.1...v0.1.2
[0.1.1]: https://github.com/camiu01/Obbo/compare/v0.1.0...v0.1.1
[0.1.0]: https://github.com/camiu01/Obbo/releases/tag/v0.1.0
