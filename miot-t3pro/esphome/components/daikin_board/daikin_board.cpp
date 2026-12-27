#include "daikin_board.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome::daikin_board {

static const char *const TAG = "daikin_board";

static bool read_id(i2c::I2CBus *bus, uint8_t reg, uint16_t &value) {
  uint8_t data[2];
  if (bus->write(0x40, &reg, 1) != i2c::ERROR_OK || bus->read(0x40, data, 2) != i2c::ERROR_OK)
    return false;
  value = (uint16_t(data[0]) << 8) | data[1];
  return true;
}

static bool probe_hdc(i2c::I2CBus *bus) {
  for (unsigned attempt = 0; attempt < 3; ++attempt) {
    if (attempt)
      delay(10);
    uint16_t manufacturer, device;
    if (read_id(bus, 0xFE, manufacturer) && read_id(bus, 0xFF, device) && is_hdc1080(manufacturer, device))
      return true;
  }
  return false;
}

void Board::detect(i2c::I2CBus *shared, size_t requested) {
  shared_ = shared;
  const auto mode = requested == 1 ? Model::AA : requested == 2 ? Model::AB : Model::UNKNOWN;
  delay(20);  // HDC1080 power-up time
  const bool shared_hdc = probe_hdc(shared_);
  bool separate_hdc = false;
  // GPIO19 is AA's button. Do not start the second I2C controller on a known AA.
  if (!shared_hdc && mode != Model::AA) {
    gpio_set_direction(GPIO_NUM_19, GPIO_MODE_INPUT);
    gpio_set_direction(GPIO_NUM_21, GPIO_MODE_INPUT);
    // Use the same weak pull-ups as the original AB bus. Leave a low line alone in Auto.
    gpio_pullup_en(GPIO_NUM_19);
    gpio_pullup_en(GPIO_NUM_21);
    delay(2);
    if (mode == Model::AB || (gpio_get_level(GPIO_NUM_19) && gpio_get_level(GPIO_NUM_21))) {
      separate_.set_sda_pin(19);
      separate_.set_scl_pin(21);
      separate_.set_sda_pullup_enabled(true);
      separate_.set_scl_pullup_enabled(true);
      separate_.set_frequency(50000);
      separate_.set_scan(false);
      separate_.setup();
      if (!separate_.is_failed()) {
        separate_hdc = probe_hdc(&separate_);
        sgp_.set_i2c_bus(&separate_);
        sgp_.set_i2c_address(0x58);
        // Sensirion helper validates CRC. The top nibble distinguishes SGP30 from SGPC3.
        for (unsigned attempt = 0; attempt < 3 && !sgp_present_; ++attempt) {
          uint16_t features;
          sgp_present_ = sgp_.get_register(0x202F, features, 2) && (features >> 12) == 0;
          if (!sgp_present_)
            delay(10);
        }
      }
    } else {
      gpio_pullup_dis(GPIO_NUM_19);
      gpio_pullup_dis(GPIO_NUM_21);
    }
  }
  model_ = select_model(mode, shared_hdc, separate_hdc, sgp_present_);
  confirmed_ = model_ != Model::UNKNOWN && (shared_hdc || separate_hdc || sgp_present_);
  ESP_LOGI(TAG, "Active board: %s (mode=%u, shared HDC=%d, separate HDC=%d, SGP30=%d)",
           model(), unsigned(requested), shared_hdc, separate_hdc, sgp_present_);
  if (!confirmed_)
    ESP_LOGW(TAG, "Hardware unconfirmed. Physical re-pair disabled. Check Board Mode and restart.");
}

const char *Board::model() const {
  if (model_ == Model::AA)
    return confirmed_ ? "BRY88AA151K" : "BRY88AA151K (manual, unverified)";
  if (model_ == Model::AB)
    return confirmed_ ? "BRY88AB151K" : "BRY88AB151K (manual, unverified)";
  return "Unknown - check Board Mode and restart";
}

static void configure(template_::TemplateNumber *number, Range range) {
  number->traits.set_min_value(range.min);
  number->traits.set_max_value(range.max);
  number->traits.set_step(range.step);
  // Restore only valid user values. Never overwrite preferences on a detection failure.
  float saved;
  auto pref = number->make_entity_preference<float>();
  if (!pref.load(&saved) || !range.valid(saved))
    number->publish_state(range.initial);
}

void Board::configure_numbers(template_::TemplateNumber *temperature, template_::TemplateNumber *humidity,
                              template_::TemplateNumber *multiplier, template_::TemplateNumber *limit,
                              template_::TemplateNumber *threshold) {
  if (model_ == Model::UNKNOWN)
    return;
  const bool aa = model_ == Model::AA;
  configure(temperature, aa ? Range{-2, 3, 0.1f, 1} : Range{0, 10, 0.1f, 6});
  configure(humidity, aa ? Range{0.9f, 1.1f, 0.01f, 1} : Range{1, 1.6f, 0.01f, 1.4f});
  configure(multiplier, aa ? Range{0.3f, 3, 0.05f, 1} : Range{1, 5, 0.1f, 3});
  configure(limit, aa ? Range{3000, 10000, 1000, 5000} : Range{5000, 20000, 1000, 10000});
  configure(threshold, aa ? Range{0, 10000, 1000, 1000} : Range{0, 20000, 1000, 1000});
}

void Board::start(sensor::Sensor *temperature, sensor::Sensor *humidity, sensor::Sensor *sgp_raw,
                  sensor::Sensor *tgs_raw) {
  if (model_ == Model::UNKNOWN)
    return;
  const bool aa = model_ == Model::AA;
  led_ = aa ? GPIO_NUM_5 : GPIO_NUM_4;
  button_ = aa ? GPIO_NUM_19 : GPIO_NUM_34;
  if (confirmed_) {
    gpio_set_direction(button_, GPIO_MODE_INPUT);
    gpio_set_level(led_, 0);
    gpio_set_direction(led_, GPIO_MODE_OUTPUT);
    pins_ready_ = true;
  }

  if (!aa && separate_.is_failed())
    return;
  hdc_.set_i2c_bus(aa ? shared_ : &separate_);
  hdc_.set_i2c_address(0x40);
  hdc_.set_temperature_sensor(temperature);
  hdc_.set_humidity_sensor(humidity);
  hdc_.set_update_interval(aa ? 15000 : 6000);
  hdc_.setup();
  hdc_.start_poller();

  if (aa) {
    adc_.set_channel(ADC_UNIT_1, ADC_CHANNEL_6);  // GPIO34, ADC1 works alongside Wi-Fi
    adc_.set_autorange(true);
    adc_.setup();
    if (!adc_.is_failed()) {
      this->set_interval(3000, [this, tgs_raw]() {
        const float volts = adc_.sample();
        if (std::isfinite(volts))
          tgs_raw->publish_state(volts);
      });
    }
  } else if (sgp_present_) {
    sgp_.set_temperature_sensor(temperature);
    sgp_.set_humidity_sensor(humidity);
    sgp_.set_tvoc_sensor(sgp_raw);
    sgp_.set_store_baseline(true);
    sgp_.set_update_interval(1000);
    sgp_.setup();
    if (!sgp_.is_failed())
      sgp_.start_poller();
  } else {
    ESP_LOGW(TAG, "SGP30 not detected. TVOC unavailable.");
  }
}

void Board::set_led(bool on) {
  if (pins_ready_)
    gpio_set_level(led_, on);
}

bool Board::button_pressed() {
  return guard_.read(pins_ready_, pins_ready_ && gpio_get_level(button_));
}

}  // namespace esphome::daikin_board
