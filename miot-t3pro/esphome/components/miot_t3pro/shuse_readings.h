#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>

#include "miot_spec.h"

namespace esphome::miot_t3pro {

class ShuseReadings {
 public:
  enum Slot { TEMPERATURE, HUMIDITY, AQI, CO2, FORMALDEHYDE, TVOC, COUNT };
  static constexpr uint8_t SERVICE = 3;

  bool set_temperature(float celsius) {
    return std::isfinite(celsius) &&
           this->update_(TEMPERATURE, std::round(std::clamp(celsius, -30.0f, 100.0f) * 10.0f) / 10.0f);
  }
  bool set_humidity(float percent) {
    return std::isfinite(percent) && this->update_(HUMIDITY, std::clamp(percent, 0.0f, 100.0f));
  }
  bool set_co2(float ppm) {
    return std::isfinite(ppm) && ppm >= 0.0f && this->update_(CO2, std::round(std::min(ppm, 8000.0f)));
  }
  bool set_pm25(float micrograms_per_m3) {
    if (!std::isfinite(micrograms_per_m3) || micrograms_per_m3 < 0.0f)
      return false;
    // PM2.5 IAQI breakpoints from HJ 633-2012, applied to the latest local sample.
    constexpr std::array<float, 8> concentrations{0, 35, 75, 115, 150, 250, 350, 500};
    constexpr std::array<float, 8> indices{0, 50, 100, 150, 200, 300, 400, 500};
    const float concentration = std::min(micrograms_per_m3, concentrations.back());
    const size_t upper = std::lower_bound(concentrations.begin() + 1, concentrations.end(), concentration) -
                         concentrations.begin();
    const size_t lower = upper - 1;
    const float fraction = (concentration - concentrations[lower]) /
                           (concentrations[upper] - concentrations[lower]);
    return this->update_(AQI, std::round(indices[lower] + fraction * (indices[upper] - indices[lower])));
  }
  bool set_tvoc(float micrograms_per_m3) {
    if (!std::isfinite(micrograms_per_m3))
      return false;
    const float mg_per_m3 = std::clamp(micrograms_per_m3 / 1000.0f, 0.0f, 2.0f);
    return this->update_(TVOC, std::round(mg_per_m3 * 100.0f) / 100.0f);
  }

  miot_spec_value_t value(size_t slot) const {
    miot_spec_value_t reading{};
    reading.siid = SERVICE;
    reading.piid = PROPERTIES[slot];
    const float stored = values_[slot].load();
    if (slot == AQI || slot == CO2) {
      reading.type = MIOT_TYPE_U16;
      reading.val.u16 = static_cast<uint16_t>(stored);
    } else {
      reading.type = MIOT_TYPE_FLOAT;
      reading.val.f = stored;
    }
    return reading;
  }

  bool get(uint8_t service, uint16_t property, miot_spec_value_t *out) const {
    if (service != SERVICE)
      return false;
    const auto entry = std::find(PROPERTIES.begin(), PROPERTIES.end(), property);
    if (entry == PROPERTIES.end())
      return false;
    *out = this->value(entry - PROPERTIES.begin());
    return true;
  }

 private:
  bool update_(Slot slot, float value) { return values_[slot].exchange(value) != value; }

  static constexpr std::array<uint16_t, COUNT> PROPERTIES{1001, 1008, 1028, 1029, 1030, 1031};
  std::array<std::atomic<float>, COUNT> values_{{25.0f, 50.0f, 0.0f, 400.0f, 0.0f, 0.0f}};
};

}  // namespace esphome::miot_t3pro
