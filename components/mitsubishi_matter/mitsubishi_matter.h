#pragma once

#include "esphome/components/climate/climate.h"
#include "esphome/core/component.h"
#include "matter_adapter.h"

namespace esphome::mitsubishi_matter {

class MitsubishiMatter : public Component {
 public:
  MitsubishiMatter(climate::Climate *device, matter::MatterComponent *matter, uint16_t thermostat, uint16_t fan)
      : climate_(device), matter_(matter), thermostat_(thermostat), fan_(fan) {}

  float get_setup_priority() const override { return setup_priority::DATA; }
  void setup() override;
  void dump_config() override;

 protected:
  void on_thermostat_(uint32_t attribute, int value);
  void on_fan_(uint32_t attribute, int value);
  void schedule_sync_();
  void sync_thermostat_();
  void schedule_fan_();

  climate::Climate *climate_;
  matter::MatterComponent *matter_;
  uint16_t thermostat_;
  uint16_t fan_;
  bool ready_{false};
  bool fan_pending_{false};

  ThermostatInput<int64_t> cooling_{matter_, thermostat_, COOLING_SETPOINT,
                                    [this](int64_t value) { this->on_thermostat_(COOLING_SETPOINT, value); }};
  ThermostatInput<int64_t> heating_{matter_, thermostat_, HEATING_SETPOINT,
                                    [this](int64_t value) { this->on_thermostat_(HEATING_SETPOINT, value); }};
  ThermostatInput<uint64_t> mode_{matter_, thermostat_, SYSTEM_MODE,
                                  [this](uint64_t value) { this->on_thermostat_(SYSTEM_MODE, value); }};
};

}  // namespace esphome::mitsubishi_matter
