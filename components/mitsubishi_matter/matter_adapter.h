#pragma once

#include "esphome/components/matter/matter_component.h"
#include "esphome/core/base_automation.h"

namespace esphome::mitsubishi_matter {

constexpr uint32_t THERMOSTAT = 0x0201;
constexpr uint32_t FAN_CONTROL = 0x0202;
constexpr uint32_t LOCAL_TEMPERATURE = 0x0000;
constexpr uint32_t COOLING_SETPOINT = 0x0011;
constexpr uint32_t HEATING_SETPOINT = 0x0012;
constexpr uint32_t SYSTEM_MODE = 0x001C;

// Keep the same typed conversion, startup replay, coalescing and echo guard
// as matter.on_attribute. All three objects live as long as the bridge.
template<typename T> struct ThermostatInput {
  matter::MatterAttributeTrigger<T> trigger;
  Automation<T> automation;
  LambdaAction<T> action;

  ThermostatInput(matter::MatterComponent *parent, uint16_t endpoint, uint32_t attribute,
                  std::function<void(T)> callback)
      : trigger(parent, endpoint, THERMOSTAT, attribute), automation(&trigger), action(std::move(callback)) {
    automation.add_action(&action);
    parent->register_attribute_trigger(&trigger);
  }
};

bool build_fan(esp_matter::endpoint_t *endpoint);
void publish_fan(uint16_t endpoint, uint8_t mode);

}  // namespace esphome::mitsubishi_matter
