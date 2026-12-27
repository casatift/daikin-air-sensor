// Compile with C++17 or later. No ESPHome dependencies or hardware required.
#include "../components/daikin_board/board_logic.h"
#include <limits>

using namespace esphome::daikin_board;

constexpr Model automatic = Model::UNKNOWN;
static_assert(is_hdc1080(0x5449, 0x1050));
static_assert(!is_hdc1080(0x5449, 0x1000));
static_assert(!is_hdc1080(0xffff, 0x1050));

static_assert(select_model(automatic, true, false, false) == Model::AA);
static_assert(select_model(automatic, false, true, true) == Model::AB);
static_assert(select_model(automatic, false, false, true) == Model::AB);
static_assert(select_model(automatic, false, true, false) == Model::AB);
static_assert(select_model(automatic, false, false, false) == Model::UNKNOWN);
static_assert(select_model(automatic, true, false, true) == Model::UNKNOWN);
static_assert(select_model(Model::AB, true, false, false) == Model::UNKNOWN);
static_assert(select_model(Model::AA, false, false, false) == Model::AA);
static_assert(select_model(Model::AB, false, false, false) == Model::AB);

constexpr bool test_reset_guard() {
  ButtonGuard guard;
  return !guard.read(false, false) && !guard.read(false, true) && !guard.read(true, true)
         && !guard.read(true, false) && guard.read(true, true) && !guard.read(true, false);
}
static_assert(test_reset_guard());

constexpr Range aa_temperature{-2, 3, 0.1f, 1};
static_assert(aa_temperature.valid(-2) && aa_temperature.valid(3));
static_assert(!aa_temperature.valid(6));
static_assert(!aa_temperature.valid(std::numeric_limits<float>::quiet_NaN()));
