# Mitsubishi Matter for ESPHome

[![License: Apache 2.0](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![ESPHome CI](https://github.com/carlosriveroib/esphome-mitsubishi-matter/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/carlosriveroib/esphome-mitsubishi-matter/actions/workflows/ci.yml)

Control a Mitsubishi Electric heat pump from Apple Home over Matter on Thread.
The NanoC6 connects to the indoor unit through CN105 and keeps the wall
controller in sync. Home Assistant is not required.

## Tested hardware and software

The GitHub installation was tested on an M5Stack NanoC6 (ESP32-C6)
connected to a ducted Mitsubishi Electric unit via CN105. The firmware
was built with ESPHome 2026.12.1 and ESP-IDF.

Testing confirmed bidirectional synchronization between Apple Home and the
wall controller over Matter on Thread, including mode, target temperature,
three manual fan speeds and Auto. OTA updates over IPv6 were also verified.
The installation runs without Home Assistant.

## Install from GitHub

1. Copy the [complete NanoC6 Thread configuration](examples/nanoc6-thread-github.yaml)
   into ESPHome Device Builder. ESPHome downloads all three dependencies
   listed below. No local component files are needed.
2. Add the keys from [secrets.example.yaml](examples/secrets.example.yaml)
   to your private `secrets.yaml`. Supply the active Thread dataset in hex,
   a base64 ESPHome API key and an OTA password. Keep the double underscores
   in the key names. Never share the dataset or Matter pairing code.
3. Check the board and UART pins for your installation. The tested NanoC6
   uses GPIO1 for TX and GPIO2 for RX with a pull-up at 2400 baud. CN105
   selects 8E1. Keep serial logging disabled on this UART.
4. Confirm IPv6 connectivity and a Thread border router. The example uses
   `force_dataset: true`, so verify the dataset before installation. Keep
   `thread_srp_dns:` only if the active SRP server also provides DNS.
5. Validate and compile in Device Builder. Back up the current configuration
   and working firmware before an update. For an existing node, preserve its
   name, credentials, partitions and endpoint IDs. Use wireless installation
   if OTA is already reachable. Check whether Apple Home reconnects before
   attempting to pair again.

For a new device, use the manual code from the Matter diagnostic text sensor
to pair with Apple Home. API and OTA access require IPv6 routing to the node.

### External components

```yaml
external_components:
  - source: github://MitsubishiCN105ESPHome/MitsubishiCN105ESPHome@9c9c94a309d6ec83f634709efb6380af9cdf7445
    components: [cn105]
  - source: github://DavidvtWout/esphome-matter@fe90c5bcd3ae285024665927ef741755991406ec
    components: [matter]
  - source: github://carlosriveroib/esphome-mitsubishi-matter@v0.1.0
    components: [mitsubishi_matter, thread_srp_dns]
```

The example pins this project to [v0.1.0](CHANGELOG.md) and both external
dependencies to the revisions used for hardware testing.

## Bridge configuration

```yaml
mitsubishi_matter:
  climate_id: hp
  matter_id: mt_ac
```

| Key | Required | Description |
| --- | --- | --- |
| `climate_id` | Yes | CN105 climate ID with `supports.fan_speeds: 3` |
| `matter_id` | Yes | Matter component ID |
| `thermostat_endpoint` | No | Defaults to 1. Enable heating, cooling and auto_mode |
| `fan_endpoint` | No | Defaults to 2. Reserve this endpoint for Fan Control |

Use distinct endpoints. Keep the empty `fan:` declaration in the Matter
configuration. It enables the Fan Control cluster at build time. The bridge
registers its custom builder first to enable MultiSpeed, SpeedMax 3,
FanAuto and FanModeSequence 2.

## Behavior

**Thermostat.** Matter uses hundredths of a degree Celsius. In Auto, a 22 °C
target maps to 20.5 °C for heating and 23.5 °C for cooling. The bridge
reverses that offset on writes and ignores central targets outside the
climate limits. HEAT_COOL reports Auto but retains its separate band.
Apple Home may omit Fan Only and Dry from the mode selector.

**Fan.** Commands are ignored while the unit is off. While running, 0%
selects Auto. Percentages represent discrete levels, not measured RPM.

| Apple Home request | CN105 | FanMode | SpeedCurrent | PercentCurrent | Manual PercentSetting |
| --- | --- | ---: | ---: | ---: | ---: |
| Unit off | Off | 0 | 0 | 0 | — |
| 0% | Auto | 5 | 0 | 0 | — |
| 1–49% | Low | 1 | 1 | 25 | 25 |
| 50–99% | Medium | 2 | 2 | 75 | 66 |
| 100% | High | 3 | 3 | 100 | 100 |

The SDK rounds the requested level up. A 75% setting selects high, so the
bridge requests 66% for medium and reports 75% current.

**Synchronization.** The bridge waits for a valid room temperature, then
synchronizes on state changes and every 60 seconds. Rapid fan writes are
grouped over 350 ms. Allow for the four-second CN105 polling interval.

### Known limitation in Apple Home

Apple Home displays a continuous slider for three discrete speeds. Moving
from 25% to 38% keeps the fan on low, but the slider may show 38% until
you reopen Home. It then displays 25%. Moving from 25% to 50% switches
the fan to medium and the slider updates to 75%.

## Local development

Use the [local example](examples/nanoc6-thread.yaml) with the repository
layout intact. It loads this project from `../components` and uses the same
two pinned dependencies as the GitHub example.

Run from the repository root with a C++17 compiler and Python supported by
ESPHome 2026.12.1. The first run downloads external components.

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install esphome==2026.12.1
tests/run.sh
tests/run.sh --compile
```

The tests use disposable secrets. They cover conversions, invalid
configurations, endpoint registration order and the Fan Control build flag.
The compile option also builds the local ESP32-C6 example. Never install a
test build.

After dependency upgrades, check the generated endpoint order and verify
SpeedCurrent and PercentCurrent on the device. The bridge uses the pinned
SDK's FanControlCluster server directly. Test both directions from the wall
controller and Apple Home, including rapid changes, power-off and recovery
after a restart.

## License

This project is licensed under the [Apache License 2.0](LICENSE).
ESPHome and external components retain their respective licenses.
