#pragma once

#include <atomic>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "config.h"

#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"

#ifdef USE_ESP32
#include "esphome/components/web_server_base/web_server_base.h"
#endif

namespace esphome::knob_remote {

/// The web page and its small HTTP API:
///
///   GET  /                      the page
///   GET  /api/config            the settings, as JSON
///   POST /api/config            check and use new settings: {"ok": true}, or 422 and {"errors": [...]}
///   GET  /api/status            what the device has and does, see KnobRemote::set_status_()
///   POST /api/status            restart, "shade " and the id of an item: opens the pull-down shade there, or shade close,
///                               or "sound ", an id of sounds.h and the volume in %: plays it
///   GET  /api/test              which test is shown, and what the device reports: see Tests::to_json(). {"active": false} without
///                               one
///   POST /api/test              start, stop, or while a test is shown: reset, vibrate_short, vibrate_long, sound,
///                               "show " and a test (tab.h),
///                               "lights " and a mode (lights.h), or one for the screen or the motor:
///                               Tests::on_display_command_() and on_motor_command_(), or
///                               for the calibration of the battery: Tests::on_battery_command_()
///   GET  /api/library           what the preview of the UI library shows: see Gallery::to_json()
///   POST /api/library           what to change in it, or an operation: see Gallery::on_command()
///   GET  /api/debug             the tools of the debug menu: see Debug::to_json()
///   POST /api/debug             what to change there: see Debug::on_command()
///   GET  /api/debug/recording   the newest recording: see Recorder
///   GET  /api/screen            the picture on the screen, in RGB565
///
/// On the ESP32 it uses ESPHome's web server, which also handles the optional password. The host platform
/// (used by the simulator) has no web server in ESPHome, so there it is a minimal one on localhost.
class Web
#ifdef USE_ESP32
    : public AsyncWebHandler
#endif
{
 public:
  using Callback = std::function<void(const std::string &command)>;
  using ApplyCallback = std::function<std::vector<ConfigError>(const std::string &json)>;
  enum Api : uint8_t { TEST, LIBRARY, DEBUG, CONFIG, STATUS, APIS };

  static constexpr size_t MAX_BODY = 128 * 1024;  ///< the settings are the longest

  void set_page(const uint8_t *data, size_t size) {
    this->page_ = data;
    this->page_size_ = size;
  }
  /// The picture for GET /api/screen. It stays where it is and can change while it is sent.
  void set_screen(const uint8_t *data, size_t size) {
    this->screen_ = data;
    this->screen_size_ = size;
  }
  /// For GET /api/debug/recording. It stays where it is. nullptr: there is none.
  void set_recording(const uint8_t *data, size_t size);
  void set_on_command(Api api, Callback callback) { this->parts_[api].on_command = std::move(callback); }
  /// Called for every GET of this API, on the ESP32 from another task
  void set_on_read(Api api, std::function<void()> callback) { this->parts_[api].on_read = std::move(callback); }
  /// For POST /api/config
  void set_on_apply(ApplyCallback callback) { this->on_apply_ = std::move(callback); }
  void set_answer(Api api, const std::string &json);

  void setup();
  /// Runs commands here, so that nothing changes while a screen is being drawn
  void loop();

#ifdef USE_ESP32
  bool canHandle(AsyncWebServerRequest *request) const override;
  void handleRequest(AsyncWebServerRequest *request) override;
  void handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) override;
  bool isRequestHandlerTrivial() const override { return false; }
#endif

 protected:
  struct Part {
    Callback on_command;
    std::function<void()> on_read;
    std::string answer;
  };
  static constexpr const char *PATHS[APIS] = {"/api/test", "/api/library", "/api/debug", "/api/config", "/api/status"};  // as Api
  static constexpr const char *SCREEN_PATH = "/api/screen";
  static constexpr const char *RECORDING_PATH = "/api/debug/recording";

  struct File {
    const uint8_t *data{nullptr};
    size_t size{0};
  };

  /// APIS for another path
  template<typename T> static size_t find_api_(const T &path) {
    size_t api = 0;
    while (api < APIS && !(path == PATHS[api]))
      api++;
    return api;
  }
  bool takes_commands_(size_t api) const {
    return api < APIS && (api == CONFIG ? this->on_apply_ != nullptr : this->parts_[api].on_command != nullptr);
  }
  /// Runs a command and returns the answer for it
  std::string post_(size_t api, const std::string &body, bool &ok);
  std::string get_answer_(size_t api);
  File get_recording_();

  const uint8_t *page_{nullptr};  // gzip
  size_t page_size_{0};
  const uint8_t *screen_{nullptr};
  size_t screen_size_{0};
  File recording_;
  Mutex lock_;  // for the answers and the recording: the ESP32 answers requests in another task
  Part parts_[APIS];
  ApplyCallback on_apply_;

#ifdef USE_ESP32
  enum class Job : uint8_t { NONE, WAITING, DONE, ABANDONED };
  std::string body_;
  size_t body_api_{0};
  std::string result_;
  bool result_ok_{false};
  std::atomic<Job> job_{Job::NONE};
#else
  void answer_(int client);
  int socket_{-1};
#endif
};

}  // namespace esphome::knob_remote
