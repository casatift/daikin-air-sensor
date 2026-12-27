#pragma once

#include <cmath>
#include <cstdint>

namespace esphome::daikin_board {

enum class Model : uint8_t { UNKNOWN, AA, AB };

constexpr bool is_hdc1080(uint16_t manufacturer, uint16_t device) {
  return manufacturer == 0x5449 && device == 0x1050;
}

// A missing response on one bus is never evidence for the other board.
constexpr Model select_model(Model requested, bool shared_hdc, bool separate_hdc, bool sgp) {
  if (shared_hdc && (separate_hdc || sgp))
    return Model::UNKNOWN;
  if (shared_hdc)
    return requested == Model::AB ? Model::UNKNOWN : Model::AA;
  if (separate_hdc || sgp)
    return requested == Model::AA ? Model::UNKNOWN : Model::AB;
  return requested;
}

struct Range {
  float min;
  float max;
  float step;
  float initial;

  constexpr bool valid(float v) const { return v >= min && v <= max; }
};

// Require a released button first. Never treat a high line at boot as a long press.
class ButtonGuard {
 public:
  constexpr bool read(bool enabled, bool high) {
    if (!enabled)
      return false;
    if (!high)
      released_ = true;
    return released_ && high;
  }
 private:
  bool released_{false};
};

}  // namespace esphome::daikin_board
