#pragma once

#include <cstddef>
#include <cstdint>

namespace esphome::miot_t3pro {

// Order is persisted by the ESPHome select. Do not reorder existing options.
enum class Profile : uint8_t { T3PRO = 0, SHUSE = 1 };

constexpr Profile choose_profile(size_t saved, bool t3pro_bound, bool shuse_bound) {
  if (saved == 0 || saved == 1)
    return static_cast<Profile>(saved);
  return shuse_bound && !t3pro_bound ? Profile::SHUSE : Profile::T3PRO;
}

struct ProfileSettings {
  const char *ble_name;
  uint32_t report_ms;
  float default_gap_seconds;
};

constexpr ProfileSettings profile_settings(Profile profile) {
  return profile == Profile::SHUSE ? ProfileSettings{"SS006", 1000, 5}
                                   : ProfileSettings{"MJWSD07MMC", 15000, 15};
}

}  // namespace esphome::miot_t3pro
