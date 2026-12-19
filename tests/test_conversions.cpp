#include "components/mitsubishi_matter/conversions.h"
#include <cassert>
#include <cstdio>
#include <utility>

using namespace esphome::climate;
using namespace esphome::mitsubishi_matter;

static void test_thermostat() {
  for (const auto &[mode, value] : {
           std::pair{CLIMATE_MODE_OFF, 0}, std::pair{CLIMATE_MODE_AUTO, 1}, std::pair{CLIMATE_MODE_COOL, 3},
           std::pair{CLIMATE_MODE_HEAT, 4}, std::pair{CLIMATE_MODE_FAN_ONLY, 7}, std::pair{CLIMATE_MODE_DRY, 8}}) {
    assert(system_mode(mode) == value);
    assert(requested_mode(value, mode == CLIMATE_MODE_OFF ? CLIMATE_MODE_HEAT : CLIMATE_MODE_OFF) == mode);
    assert(!requested_mode(value, mode));
  }
  assert(!requested_mode(2, CLIMATE_MODE_OFF));
  assert(system_mode(CLIMATE_MODE_HEAT_COOL) == 1);
  assert(!requested_mode(1, CLIMATE_MODE_HEAT_COOL));
  assert(!hundredths(NAN) && !hundredths(INFINITY));
  assert(hundredths(0) == 0 && hundredths(-1.25f) == -125);
  assert(hundredths(22.506f) == 2251);
  assert(hundredths(22) == 2200);
  assert(*hundredths(22) + *setpoint_offset(CLIMATE_MODE_AUTO, true) == 2050);
  assert(*hundredths(22) + *setpoint_offset(CLIMATE_MODE_AUTO, false) == 2350);

  for (bool heating : {false, true}) {
    const auto active = heating ? CLIMATE_MODE_HEAT : CLIMATE_MODE_COOL;
    const int offset = heating ? -150 : 150;
    assert(setpoint_offset(active, heating) == 0);
    assert(!setpoint_offset(active, !heating));
    assert(!setpoint_offset(CLIMATE_MODE_HEAT_COOL, heating));
    assert(!setpoint_offset(CLIMATE_MODE_OFF, heating));
    for (auto mode : {active, CLIMATE_MODE_AUTO}) {
      auto target = [=](int center, float current = 21) {
        return requested_target(center + (mode == CLIMATE_MODE_AUTO ? offset : 0), mode, heating, current, 16, 31);
      };
      assert(target(2200) == 22);
      assert(target(2250, NAN) == 22.5f);
      assert(!target(2200, 22));
      assert(!target(2200, 22.005f));
      assert(target(1600) == 16 && target(3100) == 31);
      assert(!target(1599) && !target(3101));
    }
  }
}

static void test_fan() {
  for (int percent = 0; percent <= 100; ++percent) {
    const auto expected = percent == 0 ? CLIMATE_FAN_AUTO : percent <= 49 ? CLIMATE_FAN_LOW
                                          : percent <= 99 ? CLIMATE_FAN_MEDIUM : CLIMATE_FAN_HIGH;
    assert(requested_fan(PERCENT_SETTING, percent) == expected);
  }
  assert(!requested_fan(PERCENT_SETTING, -1) && !requested_fan(PERCENT_SETTING, 101));
  assert(!requested_fan(SPEED_SETTING, 4) && !requested_fan(SPEED_SETTING, 5));
  assert(!requested_fan(FAN_MODE, 4) && !requested_fan(FAN_MODE, 6));
  assert(!requested_fan(99, 1));
  assert(requested_fan(FAN_MODE, 5) == CLIMATE_FAN_AUTO);
  assert(!fan_mode(CLIMATE_MODE_HEAT, std::nullopt));
  assert(fan_mode(CLIMATE_MODE_OFF, std::nullopt) == 0);
  for (auto speed : {CLIMATE_FAN_AUTO, CLIMATE_FAN_LOW, CLIMATE_FAN_MEDIUM, CLIMATE_FAN_HIGH,
                     CLIMATE_FAN_MEDIUM, CLIMATE_FAN_LOW, CLIMATE_FAN_AUTO}) {
    const auto mode = *fan_mode(CLIMATE_MODE_COOL, speed);
    const auto state = fan_state(mode);
    assert(fan_mode(CLIMATE_MODE_OFF, speed) == 0);
    assert(state.mode == mode);
    assert(requested_fan(FAN_MODE, state.mode) == speed);
    assert(requested_fan(SPEED_SETTING, state.speed) == speed);
    assert(requested_fan(PERCENT_SETTING, state.percent) == speed);
    assert(requested_fan(PERCENT_SETTING, state.setting) == speed);
    assert((3 * state.setting + 99) / 100 == state.speed);
  }
  for (FanState expected : {FanState{0, 0, 0, 0}, FanState{1, 1, 25, 25}, FanState{2, 2, 75, 66},
                            FanState{3, 3, 100, 100}, FanState{5, 0, 0, 0}}) {
    const auto state = fan_state(expected.mode);
    assert(state.mode == expected.mode && state.speed == expected.speed);
    assert(state.percent == expected.percent && state.setting == expected.setting);
  }
  assert(requested_fan(PERCENT_SETTING, 25) == requested_fan(PERCENT_SETTING, 38));
}

int main() {
  test_thermostat();
  test_fan();
  std::puts("Thermostat and fan conversions passed");
}
