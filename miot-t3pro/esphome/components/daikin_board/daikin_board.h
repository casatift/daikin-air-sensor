#pragma once

#include "board_logic.h"
#include "esphome/components/adc/adc_sensor.h"
#include "esphome/components/hdc1080/hdc1080.h"
#include "esphome/components/i2c/i2c_bus_esp_idf.h"
#include "esphome/components/sgp30/sgp30.h"
#include "esphome/components/template/number/template_number.h"

namespace esphome::daikin_board {

class Board final : public Component {
 public:
  void detect(i2c::I2CBus *shared, size_t requested);
  void configure_numbers(template_::TemplateNumber *temperature, template_::TemplateNumber *humidity,
                         template_::TemplateNumber *multiplier, template_::TemplateNumber *limit,
                         template_::TemplateNumber *threshold);
  void start(sensor::Sensor *temperature, sensor::Sensor *humidity, sensor::Sensor *sgp_raw, sensor::Sensor *tgs_raw);
  const char *model() const;
  void set_led(bool on);
  bool button_pressed();

 private:
  // These drivers are owned by Board. Only start the drivers for the selected layout.
  i2c::IDFI2CBus separate_{};
  i2c::I2CBus *shared_{nullptr};
  hdc1080::HDC1080Component hdc_{};
  sgp30::SGP30Component sgp_{};
  adc::ADCSensor adc_{};
  Model model_{Model::UNKNOWN};
  ButtonGuard guard_;
  bool confirmed_{false};
  bool sgp_present_{false};
  bool pins_ready_{false};
  gpio_num_t led_{GPIO_NUM_NC};
  gpio_num_t button_{GPIO_NUM_NC};
};

}  // namespace esphome::daikin_board
