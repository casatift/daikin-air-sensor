#pragma once

#include <cstdint>
#include <deque>
#include <string>

#include "esphome/core/component.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace daikin_g3_screen {

class DaikinG3Screen : public Component, public uart::UARTDevice {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::DATA; }

  void set_temperature_sensor(sensor::Sensor *s) { this->temp_sensor_ = s; }
  void set_humidity_sensor(sensor::Sensor *s) { this->hum_sensor_ = s; }
  void set_co2_sensor(sensor::Sensor *s) { this->co2_sensor_ = s; }
  void set_pm25_sensor(sensor::Sensor *s) { this->pm25_sensor_ = s; }
  void set_tvoc_sensor(sensor::Sensor *s) { this->tvoc_sensor_ = s; }

  // Weather values pushed from Home Assistant or Web UI
  void set_weather(int temp_c, int humidity, int pm25, int weather_code);
  void set_outdoor_temp(int temp_c);
  void set_outdoor_humidity(int humidity);
  void set_outdoor_pm25(int pm25);
  void set_weather_code(int code);

  // Display brightness & Do Not Disturb (stock SWM34S service/set)
  void set_brightness(int luminance);
  void set_dnd(bool enabled, const std::string &start_tm, const std::string &end_tm);
  void set_dnd_state(bool enabled);
  void set_dnd_start(const std::string &start_tm);
  void set_dnd_end(const std::string &end_tm);

  // Stock CO2 (400ppm) & TVOC calibration (service/calibration)
  void calibrate_co2();
  void calibrate_tvoc();

  void request_snapshot();

 protected:
  struct QueuedMsg {
    std::string wire;
    uint32_t send_at_ms;
  };

  void feed_byte_(uint8_t c);
  void reset_frame_();
  void handle_frame_(const uint8_t *p, size_t n, size_t payload_at, size_t payload_size);
  bool handle_pub_(const std::string &topic, const uint8_t *payload, size_t size);
  void send_now_(const std::string &wire);
  void queue_send_(const std::string &wire, uint32_t delay_ms);
  void send_reply_(const std::string &cmd, bool ok = true, uint16_t err = 1);
  void send_delivery_(const std::string &topic, const std::string &json_body, uint32_t delay_ms = 1500);
  void send_weather_reply_(const std::string &token, uint32_t delay_ms = 1500);
  void send_display_set_();
  void send_dnd_set_();
  static bool valid_hhmm_(const std::string &s);

  sensor::Sensor *temp_sensor_{nullptr};
  sensor::Sensor *hum_sensor_{nullptr};
  sensor::Sensor *co2_sensor_{nullptr};
  sensor::Sensor *pm25_sensor_{nullptr};
  sensor::Sensor *tvoc_sensor_{nullptr};

  std::string sta_mac_;
  std::string gateway_mac_{"020000000001"};
  bool session_{true};
  uint32_t next_snapshot_ms_{0};
  uint32_t reboot_at_ms_{0};

  // Stock weather sentinels: temp=-100, humidity=200, pm25=-100, weatherCode=0
  int weather_temp_{-100};
  int weather_hum_{200};
  int weather_pm25_{-100};
  int weather_code_{0};
  std::string last_weather_token_{"ha-weather-push"};

  // Cached display & DND settings (synced from MCU snapshots)
  int display_luminance_{80};
  int display_data_type_{0};
  int display_power_screen_time_{0};
  int display_battery_screen_time_{0};
  bool dnd_state_{false};
  std::string dnd_start_{"22:00"};
  std::string dnd_end_{"07:00"};

  // StockFrame parser state
  static constexpr size_t FRAME_LIMIT = 4096;
  uint8_t buf_[FRAME_LIMIT]{};
  size_t used_{0};
  size_t payload_at_{0};
  size_t payload_size_{0};
  bool binary_{false};
  bool discard_{false};

  std::deque<QueuedMsg> tx_queue_;
};

}  // namespace daikin_g3_screen
}  // namespace esphome
