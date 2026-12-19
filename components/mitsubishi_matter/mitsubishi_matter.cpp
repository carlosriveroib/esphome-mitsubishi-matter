#include "mitsubishi_matter.h"
#include "conversions.h"
#include "esphome/core/log.h"

namespace esphome::mitsubishi_matter {

static const char *const TAG = "mitsubishi_matter";
static constexpr uint32_t SYNC_INTERVAL_MS = 60000;
static constexpr uint32_t SYNC_DELAY_MS = 500;
static constexpr uint32_t FAN_DELAY_MS = 150;
static constexpr uint32_t FAN_DEBOUNCE_MS = 350;
static constexpr uint32_t FAN_SETTLE_MS = 450;

void MitsubishiMatter::setup() {
  // Register before Matter starts. Only copy values on the Matter thread.
  for (auto attr : {FAN_MODE, PERCENT_SETTING, SPEED_SETTING}) {
    this->matter_->register_attribute_callback(this->fan_, FAN_CONTROL, attr,
                                               [this, attr](const esp_matter_attr_val_t &value) {
      if (value.is_null())
        return;
      const int n = value.val.u8;
      this->matter_->defer_to_main_loop([this, attr, n]() { this->on_fan_(attr, n); });
    });
  }
  this->climate_->add_on_state_callback([this](climate::Climate &) { this->schedule_sync_(); });
  this->set_interval(SYNC_INTERVAL_MS, [this]() { this->schedule_sync_(); });
}

void MitsubishiMatter::dump_config() {
  ESP_LOGCONFIG(TAG, "Mitsubishi Matter: thermostat %u, fan %u", this->thermostat_, this->fan_);
}

void MitsubishiMatter::on_thermostat_(uint32_t attribute, int value) {
  if (!this->ready_)
    return;
  auto &hp = *this->climate_;
  auto call = hp.make_call();
  if (attribute == SYSTEM_MODE) {
    auto mode = requested_mode(value, hp.mode);
    if (!mode)
      return;
    call.set_mode(*mode);
  } else {
    auto traits = hp.get_traits();
    auto target = requested_target(value, hp.mode, attribute == HEATING_SETPOINT, hp.target_temperature,
                                   traits.get_visual_min_temperature(), traits.get_visual_max_temperature());
    if (!target)
      return;
    call.set_target_temperature(*target);
  }
  call.perform();
}

void MitsubishiMatter::on_fan_(uint32_t attribute, int value) {
  if (!this->ready_ || this->climate_->mode == climate::CLIMATE_MODE_OFF)
    return;
  auto speed = requested_fan(attribute, value);
  if (!speed)
    return;

  this->fan_pending_ = true;
  this->set_timeout("select_fan", FAN_DEBOUNCE_MS, [this, speed = *speed]() {
    this->fan_pending_ = false;
    auto &hp = *this->climate_;
    if (hp.mode == climate::CLIMATE_MODE_OFF)
      return;
    if (hp.fan_mode != speed) {
      auto call = hp.make_call();
      call.set_fan_mode(speed);
      call.perform();
    }
    // A repeated command still schedules the normal state publication.
    this->set_timeout("select_fan", FAN_SETTLE_MS, [this]() { this->schedule_fan_(); });
  });
}

void MitsubishiMatter::schedule_sync_() {
  this->set_timeout("sync", SYNC_DELAY_MS, [this]() { this->sync_thermostat_(); });
}

void MitsubishiMatter::sync_thermostat_() {
  const auto &hp = *this->climate_;
  const auto current = hundredths(hp.current_temperature);
  if (!current)
    return;
  matter::set_attribute_value(this->thermostat_, THERMOSTAT, LOCAL_TEMPERATURE, int64_t{*current});
  matter::set_attribute_value(this->thermostat_, THERMOSTAT, SYSTEM_MODE, uint64_t{system_mode(hp.mode)});
  if (auto target = hundredths(hp.target_temperature)) {
    for (auto attr : {HEATING_SETPOINT, COOLING_SETPOINT}) {
      auto offset = setpoint_offset(hp.mode, attr == HEATING_SETPOINT);
      if (offset)
        matter::set_attribute_value(this->thermostat_, THERMOSTAT, attr, int64_t{*target + *offset});
    }
  }
  this->ready_ = true;
  this->schedule_fan_();
}

void MitsubishiMatter::schedule_fan_() {
  this->set_timeout("publish_fan", FAN_DELAY_MS, [this]() {
    if (!this->ready_ || this->fan_pending_)
      return;
    const auto &hp = *this->climate_;
    if (auto mode = fan_mode(hp.mode, hp.fan_mode))
      publish_fan(this->fan_, *mode);
  });
}

}  // namespace esphome::mitsubishi_matter
