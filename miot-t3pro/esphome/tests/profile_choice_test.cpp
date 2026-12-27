#include "../components/miot_t3pro/profile_choice.h"
#include <string_view>

using namespace esphome::miot_t3pro;

constexpr bool choices() {
  for (unsigned flags = 0; flags < 4; ++flags) {
    const bool t3 = flags & 1;
    const bool ss = flags & 2;
    if (choose_profile(0, t3, ss) != Profile::T3PRO ||
        choose_profile(1, t3, ss) != Profile::SHUSE)
      return false;
    const auto fallback = flags == 2 ? Profile::SHUSE : Profile::T3PRO;
    if (choose_profile(2, t3, ss) != fallback || choose_profile(999, t3, ss) != fallback)
      return false;
  }
  return true;
}

static_assert(choices());
constexpr auto t3 = profile_settings(Profile::T3PRO);
constexpr auto ss = profile_settings(Profile::SHUSE);
static_assert(std::string_view(t3.ble_name) == "MJWSD07MMC");
static_assert(std::string_view(ss.ble_name) == "SS006");
static_assert(t3.report_ms == 15000 && t3.default_gap_seconds == 15);
static_assert(ss.report_ms == 1000 && ss.default_gap_seconds == 5);
