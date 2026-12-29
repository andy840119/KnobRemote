#include "device_test.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"

#ifdef USE_ESP32
#include <driver/gpio.h>
#endif

namespace esphome::knob_remote {

#ifdef USE_ESP32

static const char *const TAG = "knob_remote.test";

void IRAM_ATTR DeviceTest::edge_isr(void *arg) {
  auto *line = static_cast<Line *>(arg);
  DeviceTest *test = line->test;
  const uint32_t head = test->edge_head_, next = (head + 1) % EDGES;
  if (next == test->edge_tail_) {
    test->edges_lost_ = true;
    return;
  }
  test->edges_[head].us = micros();
  test->edges_[head].line = line->index;
  test->edges_[head].level = gpio_get_level(static_cast<gpio_num_t>(line->pin)) != 0;
  test->edge_head_ = next;
}

/// The knob sensor already set up the pin and keeps counting on it, so only an interrupt is added
void DeviceTest::watch_(Line &line) {
  const auto pin = static_cast<gpio_num_t>(line.pin);
  gpio_install_isr_service(0);  // fails when ESPHome already did this for the touch screen, which is fine
  esp_err_t error = gpio_set_intr_type(pin, GPIO_INTR_ANYEDGE);
  if (error == ESP_OK)
    error = gpio_isr_handler_add(pin, DeviceTest::edge_isr, &line);
  if (error != ESP_OK)
    ESP_LOGW(TAG, "Cannot watch GPIO%d: %s", line.pin, esp_err_to_name(error));
}

void DeviceTest::unwatch_(Line &line) { gpio_isr_handler_remove(static_cast<gpio_num_t>(line.pin)); }

#else

void DeviceTest::watch_(Line &line) {}
void DeviceTest::unwatch_(Line &line) {}

#endif

void DeviceTest::start(uint32_t now) {
  this->asked_at_ = now;
  if (this->active_)
    return;
  this->active_ = true;
  this->edge_tail_ = this->edge_head_;
  this->reset();
  for (size_t i = 0; i < LINES; i++) {
    Line &line = this->lines_[i];
    line.test = this;
    line.index = i;
    if (line.pin >= 0)
      this->watch_(line);
  }
}

void DeviceTest::stop() {
  if (!this->active_)
    return;
  this->active_ = false;
  for (Line &line : this->lines_) {
    if (line.pin >= 0)
      this->unwatch_(line);
  }
  this->touch_ = {};
  this->events_.clear();
  this->events_.shrink_to_fit();
}

void DeviceTest::reset() {
  this->position_ = this->steps_right_ = this->steps_left_ = 0;
  this->event("reset");
}

bool DeviceTest::loop(uint32_t now) {
  if (this->asked_.exchange(false))
    this->asked_at_ = now;
  while (this->edge_tail_ != this->edge_head_) {
    const Edge edge = this->edges_[this->edge_tail_];
    this->edge_tail_ = (this->edge_tail_ + 1) % EDGES;
    this->event("line", edge.level ? "high" : "low", edge.line);
    this->events_.back().us = edge.us;
  }
  if (this->edges_lost_) {
    this->edges_lost_ = false;
    this->event("lost");
  }
  const bool changed = this->changed_;
  this->changed_ = false;
  return changed;
}

void DeviceTest::turned(int steps) {
  this->position_ += steps;
  (steps > 0 ? this->steps_right_ : this->steps_left_) += std::abs(steps);
  this->event("step", "", steps);
}

void DeviceTest::touched(int x, int y) {
  const bool first = !this->touch_.down;
  this->touch_ = {true, x, y};
  this->changed_ = true;
  if (first)
    this->event("touch", "down");
}

void DeviceTest::released() {
  if (!this->touch_.down)
    return;
  this->touch_.down = false;
  this->event("touch", "up");
}

void DeviceTest::event(const char *kind, const char *detail, int value) {
  this->events_.push_back({this->next_id_++, micros(), kind, detail, value});
  if (this->events_.size() > MAX_EVENTS)
    this->events_.pop_front();
  this->changed_ = true;
}

std::string DeviceTest::to_json(const std::function<void(JsonObject)> &add) const {
  // Not json::build_json(), because that cuts off everything after 5 KB, and the events need more
  JsonDocument document(json::heap_json_allocator());
  JsonObject root = document.to<JsonObject>();
  add(root);
  root["steps_per_turn"] = this->steps_per_turn_;
  root["position"] = this->position_;
  root["right"] = this->steps_right_;
  root["left"] = this->steps_left_;
  JsonArray lines = root["lines"].to<JsonArray>();
  for (const Line &line : this->lines_) {
    if (line.pin < 0)
      continue;
    JsonObject item = lines.add<JsonObject>();
    item["pin"] = line.pin;
  }
  if (this->touch_.down) {
    JsonArray touch = root["touch"].to<JsonArray>();
    touch.add(this->touch_.x);
    touch.add(this->touch_.y);
  }
  JsonArray events = root["events"].to<JsonArray>();
  for (const Event &event : this->events_) {
    JsonArray item = events.add<JsonArray>();
    item.add(event.id);
    item.add(event.us);
    item.add(event.kind);
    item.add(event.detail);
    item.add(event.value);
  }
  std::string text;
  serializeJson(document, text);
  return text;
}

}  // namespace esphome::knob_remote
