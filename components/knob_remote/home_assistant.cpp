#include "home_assistant.h"

#include "esphome/components/api/api_connection.h"
#include "esphome/components/api/api_pb2.h"
#include "esphome/components/api/api_server.h"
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
  if (!action.entity.empty()) {
    request.data.init(1);
    auto &item = request.data.emplace_back();
    item.key = ProgmemStringRef(StringRef("entity_id"));
    item.value = to_ref(action.entity);
  }
  // Sent as templates, so that Home Assistant turns "50" into a number and "[30, 80]" into a list
  if (!action.data.empty()) {
    request.data_template.init(action.data.size());
    for (const auto &entry : action.data) {
      auto &item = request.data_template.emplace_back();
      item.key = to_ref(entry.first);
      item.value = to_ref(entry.second);
    }
  }
  ESP_LOGD(TAG, "%s %s", action.name.c_str(), action.entity.c_str());
  return api::global_api_server->send_homeassistant_action(request);
}

}  // namespace esphome::knob_remote
