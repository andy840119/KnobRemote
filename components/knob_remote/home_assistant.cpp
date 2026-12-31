#include "home_assistant.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "esphome/components/api/api_connection.h"
#include "esphome/components/api/api_pb2.h"
#include "esphome/components/api/api_server.h"
#include "esphome/components/api/homeassistant_service.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.ha";

static ProgmemStringRef to_ref(const std::string &s) { return ProgmemStringRef(StringRef(s)); }

bool HomeAssistant::is_connected() const {
  // Home Assistant subscribes to states. The log viewer does not, so it does not count.
  return api::global_api_server != nullptr && api::global_api_server->is_connected_with_state_subscription();
}

void HomeAssistant::subscribe(const std::string &entity, const std::string &attribute) {
  const Key key{entity, attribute};
  if (!this->subscribed_.insert(key).second)
    return;
  optional<std::string> attr;
  if (!attribute.empty())
    attr = attribute;
  api::global_api_server->subscribe_home_assistant_state(
      entity, attr, std::function<void(StringRef)>([this, key](StringRef state) {
        this->values_[key] = std::string(state.c_str(), state.size());
        if (this->on_state_)
          this->on_state_(key.first, key.second);
      }));
  // ESPHome sends its list only once, when Home Assistant connects. For an entity added later, send the
  // same message ourselves, so that neither a restart nor a reconnect is needed.
  if (api::global_api_server->is_connected())
    this->to_announce_.push_back(key);
}

bool HomeAssistant::announce_(const Key &key) {
  api::SubscribeHomeAssistantStateResponse msg;
  msg.entity_id = StringRef(key.first);
  msg.attribute = StringRef(key.second);
  msg.once = false;
  bool sent = true;
  for (const auto &client : api::global_api_server->active_clients())
    sent = client->send_message(msg) && sent;
  return sent;
}

void HomeAssistant::loop() {
  if (this->to_announce_.empty())
    return;
  if (!api::global_api_server->is_connected()) {
    this->to_announce_.clear();  // the next connection gets the whole list
    return;
  }
  // One per loop; a full send buffer is tried again on the next loop
  if (this->announce_(this->to_announce_.back()))
    this->to_announce_.pop_back();
}

const std::string *HomeAssistant::get(const std::string &entity, const std::string &attribute) const {
  const auto it = this->values_.find({entity, attribute});
  return it == this->values_.end() ? nullptr : &it->second;
}

bool HomeAssistant::call(const Action &action) {
  if (!this->is_connected()) {
    ESP_LOGW(TAG, "Not connected, dropped %s", action.name.c_str());
    return false;
  }
  api::HomeassistantActionRequest request;
  request.service = to_ref(action.name);
  // Texts go as they are. The rest goes as templates, so that Home Assistant turns "50" into a number and "[30, 80]"
  // into a list.
  const bool plain = action.plain;
  request.data.init((action.entity.empty() ? 0 : 1) + (plain ? action.data.size() : 0));
  if (!action.entity.empty()) {
    auto &item = request.data.emplace_back();
    item.key = ProgmemStringRef(StringRef("entity_id"));
    item.value = to_ref(action.entity);
  }
  if (!action.data.empty()) {
    if (!plain)
      request.data_template.init(action.data.size());
    for (const auto &entry : action.data) {
      auto &item = plain ? request.data.emplace_back() : request.data_template.emplace_back();
      item.key = to_ref(entry.first);
      item.value = to_ref(entry.second);
    }
  }
  ESP_LOGD(TAG, "%s %s", action.name.c_str(), action.entity.c_str());
  return api::global_api_server->send_homeassistant_action(request);
}

// ---------------- Forecast ----------------

/// The answer has far more than the screen shows, so Home Assistant makes a short text from it. For each day: how many
/// days from today, day of the week, weather, highest and lowest temperature.
static const char *const FORECAST_TEMPLATE =
    "{% for d in (response.values() | first).forecast if d.get('is_daytime', true) %}"
    "{% set day = (d.datetime | as_datetime | as_local).date() %}"
    "{{ (day - now().date()).days }},{{ day.isoweekday() % 7 }},{{ d.get('condition', '') }},"
    "{{ d.get('temperature', '') }},{{ d.get('templow', '') }};{% endfor %}";
static constexpr size_t MAX_DAYS = 10;

/// A temperature without decimals, because the number is large on the screen
static std::string degrees(const std::string &text) {
  const optional<float> number = parse_number<float>(text);
  return number.has_value() ? std::to_string(std::lround(*number)) : "";
}

static std::vector<WeatherDay> parse_forecast(const std::string &text) {
  std::vector<WeatherDay> days;
  for (size_t start = 0, end; days.size() < MAX_DAYS && (end = text.find(';', start)) != std::string::npos; start = end + 1) {
    std::string parts[5];
    size_t from = start;
    for (auto &part : parts) {
      const size_t to = std::min(text.find(',', from), end);
      part = text.substr(from, to - from);
      from = std::min(to + 1, end);
    }
    const int offset = atoi(parts[0].c_str());
    if (!parts[0].empty() && offset >= 0)
      days.push_back({offset, std::clamp(atoi(parts[1].c_str()), 0, 6), parts[2], degrees(parts[3]), degrees(parts[4])});
  }
  return days;
}

void HomeAssistant::request_forecast(const std::string &entity, std::function<void(std::vector<WeatherDay>)> callback) {
  this->request_forecast_(entity, "daily", std::move(callback));
}

void HomeAssistant::request_forecast_(const std::string &entity, const char *type,
                                      std::function<void(std::vector<WeatherDay>)> callback) {
  api::HomeassistantActionRequest request;
  request.service = ProgmemStringRef(StringRef("weather.get_forecasts"));
  request.data.init(2);
  auto add = [&](const char *key, const char *value) {
    auto &item = request.data.emplace_back();
    item.key = ProgmemStringRef(StringRef(key));
    item.value = ProgmemStringRef(StringRef(value));
  };
  add("entity_id", entity.c_str());
  add("type", type);
  const uint32_t id = api::global_api_server->next_action_response_call_id();
  request.call_id = id;
  request.wants_response = true;
  request.response_template = StringRef(FORECAST_TEMPLATE);
  const bool sent = api::global_api_server->send_homeassistant_action(request);
  const bool daily = strcmp(type, "daily") == 0;
  api::global_api_server->register_action_response_callback(
      id, sent, [this, entity, daily, callback](const api::ActionResponse &response) {
        if (response.is_success()) {
          const char *text = response.get_json()["response"].as<const char *>();
          callback(parse_forecast(text == nullptr ? "" : text));
        } else if (daily && this->is_connected()) {
          this->request_forecast_(entity, "twice_daily", callback);  // some services only have this one
        } else {
          ESP_LOGW(TAG, "No forecast for %s: %s", entity.c_str(), response.get_error_message().c_str());
          callback({});
        }
      });
}

}  // namespace esphome::knob_remote
