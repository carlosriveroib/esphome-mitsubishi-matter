#pragma once

#include "esphome/components/climate/climate_mode.h"
#include <cmath>
#include <optional>

namespace esphome::mitsubishi_matter {

constexpr int AUTO_OFFSET = 150;  // Hundredths of a degree Celsius.

constexpr uint8_t system_mode(climate::ClimateMode mode) {
  using namespace climate;
  switch (mode) {
    case CLIMATE_MODE_AUTO:
    case CLIMATE_MODE_HEAT_COOL:
      return 1;
    case CLIMATE_MODE_COOL:
      return 3;
    case CLIMATE_MODE_HEAT:
      return 4;
    case CLIMATE_MODE_FAN_ONLY:
      return 7;
    case CLIMATE_MODE_DRY:
      return 8;
    default:
      return 0;
  }
}

constexpr std::optional<climate::ClimateMode> requested_mode(int value, climate::ClimateMode current) {
  using namespace climate;
  if (value == system_mode(current))
    return std::nullopt;
  switch (value) {
    case 0:
      return CLIMATE_MODE_OFF;
    case 1:
      return CLIMATE_MODE_AUTO;
    case 3:
      return CLIMATE_MODE_COOL;
    case 4:
      return CLIMATE_MODE_HEAT;
    case 7:
      return CLIMATE_MODE_FAN_ONLY;
    case 8:
      return CLIMATE_MODE_DRY;
    default:
      return std::nullopt;
  }
}

// HEAT_COOL reports Auto but has separate low/high targets in CN105.
constexpr std::optional<int> setpoint_offset(climate::ClimateMode mode, bool heating) {
  if (mode == climate::CLIMATE_MODE_AUTO)
    return heating ? -AUTO_OFFSET : AUTO_OFFSET;
  if (mode == (heating ? climate::CLIMATE_MODE_HEAT : climate::CLIMATE_MODE_COOL))
    return 0;
  return std::nullopt;
}

inline std::optional<int> hundredths(float temperature) {
  if (!std::isfinite(temperature))
    return std::nullopt;
  return std::lround(temperature * 100.0f);
}

inline std::optional<float> requested_target(int value, climate::ClimateMode mode, bool heating, float current,
                                             float minimum, float maximum) {
  auto offset = setpoint_offset(mode, heating);
  if (!offset)
    return std::nullopt;
  const float target = value / 100.0f - *offset / 100.0f;
  if (target < minimum || target > maximum || std::fabs(current - target) < 0.01f)
    return std::nullopt;
  return target;
}

constexpr uint32_t FAN_MODE = 0;
constexpr uint32_t PERCENT_SETTING = 2;
constexpr uint32_t SPEED_SETTING = 5;

constexpr std::optional<climate::ClimateFanMode> requested_fan(uint32_t attribute, int value) {
  using namespace climate;
  if (value < 0)
    return std::nullopt;
  if (attribute == PERCENT_SETTING) {
    if (value > 100)
      return std::nullopt;
    if (value == 100)
      return CLIMATE_FAN_HIGH;
    if (value >= 50)
      return CLIMATE_FAN_MEDIUM;
    return value == 0 ? CLIMATE_FAN_AUTO : CLIMATE_FAN_LOW;
  }
  if (attribute != FAN_MODE && attribute != SPEED_SETTING)
    return std::nullopt;
  switch (value) {
    case 0:
      return CLIMATE_FAN_AUTO;
    case 1:
      return CLIMATE_FAN_LOW;
    case 2:
      return CLIMATE_FAN_MEDIUM;
    case 3:
      return CLIMATE_FAN_HIGH;
    case 5:
      if (attribute == FAN_MODE)
        return CLIMATE_FAN_AUTO;
      break;
  }
  return std::nullopt;
}

struct FanState {
  uint8_t mode;
  uint8_t speed;
  uint8_t percent;
  uint8_t setting;
};

constexpr FanState fan_state(uint8_t mode) {
  // The SDK rounds ceil(3 * setting / 100). A setting of 75 would request HIGH.
  switch (mode) {
    case 1:
      return {1, 1, 25, 25};
    case 2:
      return {2, 2, 75, 66};
    case 3:
      return {3, 3, 100, 100};
    case 5:
      return {5, 0, 0, 0};
    default:
      return {0, 0, 0, 0};
  }
}

constexpr std::optional<uint8_t> fan_mode(climate::ClimateMode mode, std::optional<climate::ClimateFanMode> fan) {
  if (mode == climate::CLIMATE_MODE_OFF)
    return 0;
  if (!fan)
    return std::nullopt;
  switch (*fan) {
    case climate::CLIMATE_FAN_AUTO:
      return 5;
    case climate::CLIMATE_FAN_HIGH:
      return 3;
    case climate::CLIMATE_FAN_MEDIUM:
      return 2;
    default:
      return 1;
  }
}

}  // namespace esphome::mitsubishi_matter
