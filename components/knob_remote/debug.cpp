#include "debug.h"

#include <cmath>

#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.debug";
static constexpr const char *RECORDINGS[] = {"none", "running", "done", "failed"};  // as Recorder::State

bool Debug::loop(uint32_t now) {
  this->monitor_.loop(now);
  return this->monitor_.recorder().loop();
}

std::string Debug::to_json() const {
  JsonDocument doc;
  if (this->frame_.picture() != nullptr) {
    JsonObject screen = doc["screen"].to<JsonObject>();
    screen["width"] = this->frame_.width();
    screen["height"] = this->frame_.height();
    screen["swapped"] = this->frame_.is_swapped();
  }
  const Monitor::Shown &shown = this->monitor_.shown();
  JsonObject monitor = doc["monitor"].to<JsonObject>();
  monitor["fps"] = shown.fps;
  monitor["chart"] = shown.chart;
  monitor["cpu"] = shown.cpu;
  doc["redraw"] = this->monitor_.is_redrawing();
  doc["recording"] = RECORDINGS[static_cast<size_t>(this->recorder().state())];
  if (this->is_measuring()) {
    JsonObject measured = doc["measured"].to<JsonObject>();
    measured["pictures"] = this->frame_.fps();
    measured["refresh"] = this->frame_.refresh_period();
    const Monitor::Tearing &tearing = this->monitor_.tearing();
    JsonObject torn = measured["tearing"].to<JsonObject>();
    torn["pictures"] = tearing.pictures;
    torn["torn"] = tearing.torn;
    const Monitor::Movement &movement = this->monitor_.movement();
    if (movement.pictures > 0) {
      JsonObject newest = measured["movement"].to<JsonObject>();  // averages, in µs
      newest["pictures"] = movement.pictures;
      newest["longest"] = movement.longest;
      newest["busy"] = movement.busy() / movement.pictures;
      newest["draw"] = movement.draw / movement.pictures;
      newest["send"] = movement.send / movement.pictures;
      newest["wait"] = movement.wait / movement.pictures;
      newest["other"] = movement.other / movement.pictures;
      newest["idle"] = movement.idle / movement.pictures;
    }
    if (this->touch_rate_ > 0)
      measured["touch_rate"] = this->touch_rate_;
  }
  std::string text;
  serializeJson(doc, text);
  return text;
}

bool Debug::on_command(const std::string &json) {
  JsonDocument doc;
  if (deserializeJson(doc, json) || !doc.is<JsonObject>()) {
    ESP_LOGW(TAG, "Not a command: %s", json.c_str());
    return false;
  }
  if (this->frame_.picture() == nullptr)
    return false;  // nothing to measure or to draw on
  if (doc["record"].is<int>()) {
    const int seconds = doc["record"].as<int>();
    if (seconds > 0) {
      this->monitor_.recorder().start(seconds, this->frame_.refresh_period(), this->frame_.is_draw_buffer_internal());
    } else {
      this->monitor_.recorder().stop();
    }
  }
  const bool redraw = doc["redraw"].is<bool>();
  if (redraw)
    this->monitor_.set_redrawing(doc["redraw"].as<bool>());
  const JsonObjectConst wanted = doc["monitor"];
  if (wanted.isNull())
    return redraw;  // the first one, the others follow
  Monitor::Shown shown = this->monitor_.shown();
  shown.fps = wanted["fps"] | shown.fps;
  shown.chart = shown.fps && (wanted["chart"] | shown.chart);
  shown.cpu = shown.fps && (wanted["cpu"] | shown.cpu);
  this->monitor_.set_shown(shown);
  return true;
}

void Debug::event(const char *kind, const char *detail, int value) {
  this->monitor_.mark();
  this->monitor_.recorder().add_event(kind, detail, value);
}

void Debug::touched(int x, int y, uint32_t now) {
  if (this->touches_++ == 0)
    this->touched_since_ = now;
  this->touched_at_ = now;
  this->monitor_.recorder().add_touch(x, y);
}

void Debug::released() {
  static constexpr uint32_t ENOUGH = 10;  // reports. Fewer say little about the rate.
  const uint32_t passed = this->touched_at_ - this->touched_since_;
  if (this->touches_ > ENOUGH && passed > 0)
    this->touch_rate_ = std::lround((this->touches_ - 1) * 1000.0f / passed);
  this->touches_ = 0;
}

}  // namespace esphome::knob_remote
