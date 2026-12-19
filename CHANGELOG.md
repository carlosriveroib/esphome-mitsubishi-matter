# Changelog

All notable changes to this project will be documented here.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project follows [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.1.0] - 2026-12-19

### Added

- ESPHome external component for bidirectional control of a Mitsubishi
  Electric heat pump via CN105 and Apple Home over Matter on Thread.
- Thermostat with automatic setpoint conversion and a fan with three
  manual speeds and Auto. Both stay in sync with the wall controller.
- Complete NanoC6 configurations for GitHub installation and local
  development, with an optional Thread DNS helper and IPv6 OTA updates.
- Automated conversion tests, configuration checks and an ESP32-C6 build.

### Known issues

- Apple Home may retain a slider value within the same speed range until
  the app is reopened. For example, 38% still selects low speed.

[Unreleased]: https://github.com/carlosriveroib/esphome-mitsubishi-matter/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/carlosriveroib/esphome-mitsubishi-matter/releases/tag/v0.1.0
