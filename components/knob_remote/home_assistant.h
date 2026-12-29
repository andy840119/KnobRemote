#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "config.h"

namespace esphome::knob_remote {

/// The link to Home Assistant, through ESPHome's native API. Nothing is installed in Home Assistant, but the
/// user has to allow this device to perform actions in the ESPHome integration.
class HomeAssistant {
 public:
  using StateCallback = std::function<void(const std::string &entity, const std::string &attribute)>;

  void set_on_state(StateCallback callback) { this->on_state_ = std::move(callback); }

  /// Follow an entity (attribute empty) or one of its attributes. Safe to call again for the same one.
  void subscribe(const std::string &entity, const std::string &attribute);
  /// Last value, or nullptr when Home Assistant has not sent one
  const std::string *get(const std::string &entity, const std::string &attribute) const;

  /// Runs an action. Returns false when it could not be sent.
  bool call(const Action &action);

  /// Asks for the daily forecast of a weather entity. The callback gets the days, or none when there is no forecast.
  void request_forecast(const std::string &entity, std::function<void(std::vector<WeatherDay>)> callback);

  bool is_connected() const;
  void loop();

 protected:
  using Key = std::pair<std::string, std::string>;

  void request_forecast_(const std::string &entity, const char *type,
                         std::function<void(std::vector<WeatherDay>)> callback);
  bool announce_(const Key &key);

  std::set<Key> subscribed_;
  std::vector<Key> to_announce_;  // added after Home Assistant asked for the list
  std::map<Key, std::string> values_;
  StateCallback on_state_;
};

}  // namespace esphome::knob_remote
