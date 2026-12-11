#include "daikin_g3_screen.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "esp_mac.h"
#include "esp_system.h"
#include "esphome/components/json/json_util.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace daikin_g3_screen {

static const char *const TAG = "daikin_g3";

void DaikinG3Screen::setup() {
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  char buf[16];
  snprintf(buf, sizeof(buf), "%02X%02X%02X%02X%02X%02X",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  this->sta_mac_ = buf;
  this->session_ = true;
  this->next_snapshot_ms_ = millis() + 8000;
  ESP_LOGI(TAG, "Initialized Daikin G3 stock screen UART bridge v2 (STA MAC: %s)", this->sta_mac_.c_str());
}

void DaikinG3Screen::loop() {
  uint32_t now = millis();

  if (this->reboot_at_ms_ != 0 && (int32_t) (now - this->reboot_at_ms_) >= 0) {
    esp_restart();
  }

  while (this->available() > 0) {
    uint8_t c = 0;
    if (!this->read_byte(&c)) break;
    this->feed_byte_(c);
  }

  while (!this->tx_queue_.empty()) {
    if ((int32_t) (now - this->tx_queue_.front().send_at_ms) < 0) break;
    this->send_now_(this->tx_queue_.front().wire);
    this->tx_queue_.pop_front();
  }

  if (this->session_ && this->next_snapshot_ms_ != 0 && (int32_t) (now - this->next_snapshot_ms_) >= 0) {
    this->next_snapshot_ms_ = now + 30000;
    this->request_snapshot();
  }
}

void DaikinG3Screen::reset_frame_() {
  this->used_ = 0;
  this->payload_at_ = 0;
  this->payload_size_ = 0;
  this->binary_ = false;
  this->discard_ = false;
}

void DaikinG3Screen::feed_byte_(uint8_t c) {
  if (this->discard_) {
    if (c == '\n') this->reset_frame_();
    return;
  }
  if (this->used_ >= FRAME_LIMIT) {
    this->reset_frame_();
    this->discard_ = true;
    return;
  }
  this->buf_[this->used_++] = c;
  if (!this->binary_ && this->used_ >= 4 && memcmp(this->buf_, "pub ", 4) == 0) {
    size_t topic = 4;
    while (topic < this->used_ && this->buf_[topic] != ' ') ++topic;
    if (topic < this->used_) {
      size_t pos = topic + 1;
      size_t n = 0;
      bool digits = false;
      while (pos < this->used_ && this->buf_[pos] >= '0' && this->buf_[pos] <= '9') {
        digits = true;
        n = n * 10 + (this->buf_[pos++] - '0');
        if (n > 2048) {
          this->reset_frame_();
          this->discard_ = true;
          return;
        }
      }
      if (pos < this->used_) {
        if (!digits || this->buf_[pos] != ' ') {
          this->reset_frame_();
          this->discard_ = true;
          return;
        }
        this->binary_ = true;
        this->payload_at_ = pos + 1;
        this->payload_size_ = n;
      }
    }
  }
  if (this->binary_ && this->used_ < this->payload_at_ + this->payload_size_) {
    return;
  }
  if (c == '\n' && this->used_ >= 2 && this->buf_[this->used_ - 2] == '\r') {
    if (!this->binary_ || this->used_ >= this->payload_at_ + this->payload_size_ + 2) {
      this->handle_frame_(this->buf_, this->used_ - 2, this->payload_at_, this->payload_size_);
      this->reset_frame_();
    }
  }
}

void DaikinG3Screen::send_now_(const std::string &wire) {
  if (wire.empty() || wire.size() > 3072) return;
  this->write_array(reinterpret_cast<const uint8_t *>(wire.data()), wire.size());
}

void DaikinG3Screen::queue_send_(const std::string &wire, uint32_t delay_ms) {
  if (delay_ms == 0) {
    this->send_now_(wire);
    return;
  }
  if (this->tx_queue_.size() >= 16) {
    this->tx_queue_.pop_front();
  }
  this->tx_queue_.push_back(QueuedMsg{wire, millis() + delay_ms});
}

void DaikinG3Screen::send_reply_(const std::string &cmd, bool ok, uint16_t err) {
  char suffix[32];
  if (ok) {
    snprintf(suffix, sizeof(suffix), ":OK\r\n");
  } else {
    snprintf(suffix, sizeof(suffix), ":ERROR<%04X>\r\n", (unsigned) err);
  }
  this->send_now_("+" + cmd + suffix);
}

void DaikinG3Screen::send_delivery_(const std::string &topic, const std::string &json_body, uint32_t delay_ms) {
  char len_buf[16];
  snprintf(len_buf, sizeof(len_buf), "%u", (unsigned) json_body.size());
  std::string wire = "+sub_recv:" + topic + "," + len_buf + "," + json_body + "\r\n";
  this->queue_send_(wire, delay_ms);
}

void DaikinG3Screen::send_weather_reply_(const std::string &token, uint32_t delay_ms) {
  int64_t ts_ms = (int64_t) time(nullptr) * 1000LL;
  char body[256];
  snprintf(body, sizeof(body),
           "{\"code\":0,\"client_token\":\"%s\",\"timestamp\":%lld,"
           "\"data\":{\"temperature\":%d,\"humidity\":%d,\"pm25\":%d,\"weatherCode\":%d}}",
           token.c_str(), (long long) ts_ms,
           this->weather_temp_, this->weather_hum_, this->weather_pm25_, this->weather_code_);
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/event_response/get_weather";
  this->send_delivery_(route, body, delay_ms);
}

void DaikinG3Screen::set_weather(int temp_c, int humidity, int pm25, int weather_code) {
  this->weather_temp_ = (temp_c >= -50 && temp_c <= 70) ? temp_c : -100;
  this->weather_hum_ = (humidity >= 0 && humidity <= 100) ? humidity : 200;
  this->weather_pm25_ = (pm25 >= 0 && pm25 <= 999) ? pm25 : -100;
  this->weather_code_ = (weather_code >= 0 && weather_code <= 8) ? weather_code : 0;
  ESP_LOGI(TAG, "Updated outdoor weather: temp=%d hum=%d pm25=%d code=%d",
           this->weather_temp_, this->weather_hum_, this->weather_pm25_, this->weather_code_);
  if (this->session_) {
    this->send_weather_reply_(this->last_weather_token_, 100);
  }
}

void DaikinG3Screen::set_outdoor_temp(int temp_c) {
  this->set_weather(temp_c, this->weather_hum_, this->weather_pm25_, this->weather_code_);
}

void DaikinG3Screen::set_outdoor_humidity(int humidity) {
  this->set_weather(this->weather_temp_, humidity, this->weather_pm25_, this->weather_code_);
}

void DaikinG3Screen::set_outdoor_pm25(int pm25) {
  this->set_weather(this->weather_temp_, this->weather_hum_, pm25, this->weather_code_);
}

void DaikinG3Screen::set_weather_code(int code) {
  this->set_weather(this->weather_temp_, this->weather_hum_, this->weather_pm25_, code);
}

bool DaikinG3Screen::valid_hhmm_(const std::string &s) {
  return s.size() == 5 && s[2] == ':' &&
         s[0] >= '0' && s[0] <= '2' &&
         s[1] >= '0' && s[1] <= '9' &&
         (s[0] != '2' || s[1] <= '3') &&
         s[3] >= '0' && s[3] <= '5' &&
         s[4] >= '0' && s[4] <= '9';
}

void DaikinG3Screen::send_display_set_() {
  if (!this->session_) return;
  char body[256];
  snprintf(body, sizeof(body),
           "{\"client_token\":\"esphome-disp-%lu\",\"data\":{\"display\":{"
           "\"luminance\":%d,\"data_type\":%d,\"power_screen_time\":%d,\"battery_screen_time\":%d}}}",
           (unsigned long) millis(),
           this->display_luminance_, this->display_data_type_,
           this->display_power_screen_time_, this->display_battery_screen_time_);
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/service/set";
  this->send_delivery_(route, body, 50);
}

void DaikinG3Screen::set_brightness(int luminance) {
  if (luminance < 0) luminance = 0;
  if (luminance > 100) luminance = 100;
  this->display_luminance_ = luminance;
  ESP_LOGI(TAG, "Setting screen luminance=%d%%", luminance);
  this->send_display_set_();
}

void DaikinG3Screen::send_dnd_set_() {
  if (!this->session_) return;
  char body[256];
  snprintf(body, sizeof(body),
           "{\"client_token\":\"esphome-dnd-%lu\",\"data\":{\"no_disturb\":{"
           "\"state\":%s,\"start_tm\":\"%s\",\"end_tm\":\"%s\"}}}",
           (unsigned long) millis(),
           this->dnd_state_ ? "true" : "false",
           this->dnd_start_.c_str(), this->dnd_end_.c_str());
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/service/set";
  this->send_delivery_(route, body, 50);
}

void DaikinG3Screen::set_dnd(bool enabled, const std::string &start_tm, const std::string &end_tm) {
  this->dnd_state_ = enabled;
  if (valid_hhmm_(start_tm)) this->dnd_start_ = start_tm;
  if (valid_hhmm_(end_tm)) this->dnd_end_ = end_tm;
  ESP_LOGI(TAG, "Setting DND: state=%s start=%s end=%s",
           this->dnd_state_ ? "on" : "off", this->dnd_start_.c_str(), this->dnd_end_.c_str());
  this->send_dnd_set_();
}

void DaikinG3Screen::set_dnd_state(bool enabled) {
  this->set_dnd(enabled, this->dnd_start_, this->dnd_end_);
}

void DaikinG3Screen::set_dnd_start(const std::string &start_tm) {
  if (!valid_hhmm_(start_tm)) {
    ESP_LOGW(TAG, "Invalid DND start time '%s' (expected HH:MM)", start_tm.c_str());
    return;
  }
  this->set_dnd(this->dnd_state_, start_tm, this->dnd_end_);
}

void DaikinG3Screen::set_dnd_end(const std::string &end_tm) {
  if (!valid_hhmm_(end_tm)) {
    ESP_LOGW(TAG, "Invalid DND end time '%s' (expected HH:MM)", end_tm.c_str());
    return;
  }
  this->set_dnd(this->dnd_state_, this->dnd_start_, end_tm);
}

void DaikinG3Screen::calibrate_co2() {
  if (!this->session_) return;
  char body[160];
  snprintf(body, sizeof(body),
           "{\"client_token\":\"esphome-cal-co2-%lu\",\"data\":{\"co2\":1,\"tvoc\":0}}",
           (unsigned long) millis());
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/service/calibration";
  ESP_LOGI(TAG, "Sending CO2 400ppm calibration command to screen MCU");
  this->send_delivery_(route, body, 50);
}

void DaikinG3Screen::calibrate_tvoc() {
  if (!this->session_) return;
  char body[160];
  snprintf(body, sizeof(body),
           "{\"client_token\":\"esphome-cal-tvoc-%lu\",\"data\":{\"co2\":0,\"tvoc\":1}}",
           (unsigned long) millis());
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/service/calibration";
  ESP_LOGI(TAG, "Sending TVOC calibration command to screen MCU");
  this->send_delivery_(route, body, 50);
}

void DaikinG3Screen::request_snapshot() {
  if (!this->session_) return;
  char body[128];
  snprintf(body, sizeof(body), "{\"client_token\":\"esphome-snap-%lu\",\"data\":{}}",
           (unsigned long) millis());
  std::string route = "SENSOR/" + this->sta_mac_ + "/mqtt/service/get_snapshot";
  this->send_delivery_(route, body, 0);
}

static bool ends_with(const std::string &s, const char *suffix) {
  size_t slen = strlen(suffix);
  return s.size() >= slen && s.compare(s.size() - slen, slen, suffix) == 0;
}

bool DaikinG3Screen::handle_pub_(const std::string &topic, const uint8_t *payload, size_t size) {
  std::string root = "SENSOR/" + this->sta_mac_;
  std::string gw_prefix = "IPBOX/" + this->gateway_mac_ + "/" + root + "/";
  if (topic.rfind(root + "/", 0) != 0 && topic.rfind(gw_prefix, 0) != 0) {
    return false;
  }
  if (ends_with(topic, "/upload_data")) {
    return true;
  }

  std::string json_str(reinterpret_cast<const char *>(payload), size);
  bool handled = false;
  json::parse_json(json_str, [&](JsonObject doc) -> bool {
    const char *tok_c = doc["client_token"] | "";
    std::string token(tok_c);
    if (token.empty() || token.size() > 128) return false;

    if (ends_with(topic, "/service_response/set")) {
      int code = doc["code"] | -1;
      ESP_LOGI(TAG, "MCU service/set response: code=%d token=%s", code, token.c_str());
      this->request_snapshot();
      handled = true;
      return true;
    }
    if (ends_with(topic, "/service_response/calibration")) {
      int code = doc["code"] | -1;
      ESP_LOGI(TAG, "MCU calibration response: code=%d token=%s", code, token.c_str());
      handled = true;
      return true;
    }

    if (ends_with(topic, "/upload_snapshot") || ends_with(topic, "/service_response/get_snapshot")) {
      JsonObjectConst setting = doc["data"]["setting"];
      if (!setting.isNull()) {
        JsonObjectConst disp = setting["display"];
        if (!disp.isNull()) {
          if (disp["luminance"].is<int>()) this->display_luminance_ = disp["luminance"].as<int>();
          if (disp["data_type"].is<int>()) this->display_data_type_ = disp["data_type"].as<int>();
          if (disp["power_screen_time"].is<int>()) this->display_power_screen_time_ = disp["power_screen_time"].as<int>();
          if (disp["battery_screen_time"].is<int>()) this->display_battery_screen_time_ = disp["battery_screen_time"].as<int>();
        }
        JsonObjectConst dnd = setting["no_disturb"];
        if (!dnd.isNull()) {
          if (dnd["state"].is<bool>()) this->dnd_state_ = dnd["state"].as<bool>();
          const char *st = dnd["start_tm"] | "";
          const char *et = dnd["end_tm"] | "";
          if (valid_hhmm_(st)) this->dnd_start_ = st;
          if (valid_hhmm_(et)) this->dnd_end_ = et;
        }
      }

      JsonObjectConst status = doc["data"]["status"];
      if (!status.isNull()) {
        if ((status["temp_status"] | 0u) == 0x51 && status["temp"].is<float>()) {
          float t = status["temp"].as<float>() / 10.0f;
          if (std::isfinite(t) && this->temp_sensor_ != nullptr) this->temp_sensor_->publish_state(t);
        }
        if ((status["humidity_status"] | 0u) == 0x51 && status["humidity"].is<float>()) {
          float h = status["humidity"].as<float>();
          if (std::isfinite(h) && this->hum_sensor_ != nullptr) this->hum_sensor_->publish_state(h);
        }
        if ((status["co2_status"] | 0u) == 0x51 && status["co2"].is<float>()) {
          float c = status["co2"].as<float>();
          if (std::isfinite(c) && this->co2_sensor_ != nullptr) this->co2_sensor_->publish_state(c);
        }
        if ((status["pm25_status"] | 0u) == 0x51 && status["pm25"].is<float>()) {
          float p = status["pm25"].as<float>();
          if (std::isfinite(p) && this->pm25_sensor_ != nullptr) this->pm25_sensor_->publish_state(p);
        }
        if ((status["tvoc_status"] | 0u) == 0x51 && status["tvoc"].is<unsigned>()) {
          unsigned v = status["tvoc"].as<unsigned>();
          if (v <= 2000 && this->tvoc_sensor_ != nullptr) this->tvoc_sensor_->publish_state((float) v);
        }
      }
      if (ends_with(topic, "/service_response/get_snapshot")) {
        handled = true;
        return true;
      }
      int64_t ts_ms = (int64_t) time(nullptr) * 1000LL;
      char body[200];
      snprintf(body, sizeof(body),
               "{\"code\":0,\"client_token\":\"%s\",\"timestamp\":%lld,\"data\":{}}",
               token.c_str(), (long long) ts_ms);
      this->send_delivery_(root + "/mqtt/event_response/snapshot_upload", body, 1500);
      handled = true;
      return true;
    }

    if (ends_with(topic, "/get_weather")) {
      this->last_weather_token_ = token;
      this->send_weather_reply_(token, 1500);
      handled = true;
      return true;
    }

    int64_t ts_ms = (int64_t) time(nullptr) * 1000LL;
    char body[256];
    if (ends_with(topic, "/login_ipbox")) {
      snprintf(body, sizeof(body),
               "{\"code\":0,\"client_token\":\"%s\",\"timestamp\":%lld,\"data\":{}}",
               token.c_str(), (long long) ts_ms);
      this->send_delivery_(root + "/IPBOX/" + this->gateway_mac_ + "/mqtt/event_response/login_ipbox", body, 1500);
      handled = true;
      return true;
    }
    if (ends_with(topic, "/get_filter_sensor3")) {
      snprintf(body, sizeof(body),
               "{\"code\":0,\"client_token\":\"%s\",\"timestamp\":%lld,\"data\":{\"filter_infos\":[]}}",
               token.c_str(), (long long) ts_ms);
      std::string route = topic;
      size_t idx = route.find("/service/");
      if (idx != std::string::npos) route.replace(idx, 9, "/service_response/");
      this->send_delivery_(route, body, 1500);
      handled = true;
      return true;
    }
    if (ends_with(topic, "/get_error_sensor3")) {
      snprintf(body, sizeof(body),
               "{\"code\":0,\"client_token\":\"%s\",\"timestamp\":%lld,\"data\":{\"error_infos\":[]}}",
               token.c_str(), (long long) ts_ms);
      std::string route = topic;
      size_t idx = route.find("/service/");
      if (idx != std::string::npos) route.replace(idx, 9, "/service_response/");
      this->send_delivery_(route, body, 1500);
      handled = true;
      return true;
    }
    if (topic.find("/service_response/") != std::string::npos) {
      handled = true;
      return true;
    }
    return false;
  });
  return handled;
}

void DaikinG3Screen::handle_frame_(const uint8_t *p, size_t n, size_t payload_at, size_t payload_size) {
  size_t end = 0;
  while (end < n && p[end] != ' ') ++end;
  std::string cmd(reinterpret_cast<const char *>(p), end);

  if (cmd == "pub") {
    size_t topic_end = 4;
    while (topic_end < n && p[topic_end] != ' ') ++topic_end;
    std::string topic(reinterpret_cast<const char *>(p + 4), topic_end - 4);
    bool ok = this->session_ && payload_at > 0 && this->handle_pub_(topic, p + payload_at, payload_size);
    this->send_reply_("pub", ok, ok ? 0 : 0x43);
    return;
  }

  bool wifi_ok = wifi::global_wifi_component != nullptr && wifi::global_wifi_component->is_connected();
  int rssi = wifi_ok ? wifi::global_wifi_component->wifi_rssi() : -100;

  if (cmd == "mac?") {
    this->send_now_("+mac:" + this->sta_mac_ + "\r\n");
  } else if (cmd == "version?") {
    this->send_now_("+version:V01.02.00\r\n");
  } else if (cmd == "gateway_mac?") {
    this->send_now_("+gateway_mac:" + this->gateway_mac_ + "\r\n");
  } else if (cmd == "wifi_state?") {
    char resp[48];
    snprintf(resp, sizeof(resp), "+wifi_state:%d,%d\r\n", wifi_ok ? 2 : 0, rssi);
    this->send_now_(resp);
  } else if (cmd == "mqtt_user_cfg") {
    this->send_reply_(cmd, true);
  } else if (cmd == "mqtt_conn") {
    this->session_ = true;
    this->send_reply_(cmd, true);
    this->next_snapshot_ms_ = millis() + 8000;
    ESP_LOGI(TAG, "Stock screen MCU local session opened");
  } else if (cmd == "mqtt_conn?") {
    char resp[64];
    snprintf(resp, sizeof(resp), "+mqtt_conn:%d,0,esphome-local,0,0\r\n", this->session_ ? 2 : 0);
    this->send_now_(resp);
  } else if (cmd == "mqtt_clean") {
    this->session_ = false;
    this->send_reply_(cmd, true);
  } else if (cmd == "sub" || cmd == "unsub") {
    this->send_reply_(cmd, this->session_, 0x63);
  } else if (cmd == "sta_con") {
    this->send_reply_(cmd, wifi_ok, 0x21);
  } else if (cmd == "router?" || cmd == "net_cfg?") {
    this->send_reply_(cmd.substr(0, cmd.size() - 1), true);
  } else if (cmd == "sntp") {
    time_t now_utc = time(nullptr);
    if (now_utc > 1700000000) {
      char resp[48];
      snprintf(resp, sizeof(resp), "+sntp:%lu\r\n", (unsigned long) now_utc);
      this->send_now_(resp);
    } else {
      this->send_reply_(cmd, false, 0x30);
    }
  } else if (cmd == "ble_state?") {
    this->send_now_("+ble_state:0\r\n");
  } else if (cmd == "espnow_state?") {
    this->send_now_("+espnow_state:0\r\n");
  } else if (cmd == "ble_cfg") {
    this->send_reply_(cmd, false, 0x70);
  } else if (cmd == "stop_ble_cfg") {
    this->send_reply_(cmd, true);
  } else if (cmd == "free") {
    char resp[48];
    snprintf(resp, sizeof(resp), "+free:%lu\r\n", (unsigned long) esp_get_free_heap_size());
    this->send_now_(resp);
  } else if (cmd == "restart") {
    this->send_reply_(cmd, true);
    this->reboot_at_ms_ = millis() + 500;
  } else if (cmd == "start_ota") {
    this->send_reply_(cmd, false, 0x34);
  } else if (cmd == "heap" || cmd == "runtime?" || cmd == "bin_summary") {
    this->send_reply_(cmd, false, 0x70);
  } else if (cmd == "clear_net_cfg") {
    this->send_reply_(cmd, false, 0x70);
  }
}

}  // namespace daikin_g3_screen
}  // namespace esphome
