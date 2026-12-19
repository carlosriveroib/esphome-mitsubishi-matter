#include "matter_adapter.h"
#include "conversions.h"
#include "esphome/core/log.h"
#include <app/clusters/fan-control-server/FanControlCluster.h>
#include <data_model_provider/esp_matter_data_model_provider.h>

namespace esphome::mitsubishi_matter {

static const char *const TAG = "mitsubishi_matter.fan";

bool build_fan(esp_matter::endpoint_t *endpoint) {
  esp_matter::endpoint::fan::config_t device{};
  device.fan_control.fan_mode_sequence = 2;
  if (esp_matter::endpoint::fan::add(endpoint, &device) != ESP_OK)
    return false;
  auto *cluster = esp_matter::cluster::get(endpoint, FAN_CONTROL);
  if (!cluster)
    return false;
  namespace feature = esp_matter::cluster::fan_control::feature;
  feature::multi_speed::config_t config{};
  config.speed_max = 3;
  return feature::multi_speed::add(cluster, &config) == ESP_OK && feature::fan_auto::add(cluster) == ESP_OK;
}

static void update_fan(intptr_t context) {
  using namespace chip::app;
  const auto endpoint = static_cast<uint16_t>(context >> 8);
  const auto state = fan_state(static_cast<uint8_t>(context));
  auto &registry = esp_matter::data_model::provider::get_instance().registry();
  auto *base = registry.Get(ConcreteClusterPath(endpoint, FAN_CONTROL));
  if (!base) {
    ESP_LOGE(TAG, "Fan Control unavailable on endpoint %u", endpoint);
    return;
  }
  // The pinned SDK owns this server. Generic attribute writes leave Current at zero.
  auto *fan = static_cast<Clusters::FanControlCluster *>(base);
  if (state.speed == 0) {
    using Mode = Clusters::FanControl::FanModeEnum;
    fan->SetFanMode(state.mode == 5 ? Mode::kAuto : Mode::kOff);
  } else {
    fan->SetPercentSetting(DataModel::MakeNullable(state.setting));
    fan->SetSpeedSetting(DataModel::MakeNullable(state.speed));
  }
  fan->SetSpeedCurrent(state.speed);
  fan->SetPercentCurrent(state.percent);
}

void publish_fan(uint16_t endpoint, uint8_t mode) {
  // ScheduleWork accepts one integer. Pass a snapshot without borrowing loop state.
  const intptr_t context = (static_cast<intptr_t>(endpoint) << 8) | mode;
  if (chip::DeviceLayer::PlatformMgr().ScheduleWork(update_fan, context) != CHIP_NO_ERROR)
    ESP_LOGE(TAG, "Could not schedule fan update");
}

}  // namespace esphome::mitsubishi_matter
