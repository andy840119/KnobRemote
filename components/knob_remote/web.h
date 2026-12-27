#pragma once

#include <atomic>
#include <functional>
#include <string>

#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"

#ifdef USE_ESP32
#include "esphome/components/web_server_base/web_server_base.h"
#endif

namespace esphome::knob_remote {

/// The web page and its small HTTP API:
///
///   GET  /            the page
///   GET  /api/test    which test is shown, and what the device reports: see KnobRemote::test_json_()
///   POST /api/test    reset, vibrate_short, vibrate_long, sound, "show " and a test (tab.h),
///                     "lights " and a mode (lights.h), or one for the screen or the motor:
///                     KnobRemote::on_display_command_() and on_motor_command_()
///
/// On the ESP32 it uses ESPHome's web server, which also handles the optional password. The host platform
/// (used by the simulator) has no web server in ESPHome, so there it is a minimal one on localhost.
class Web
#ifdef USE_ESP32
    : public AsyncWebHandler
#endif
{
 public:
  using TestCallback = std::function<void(const std::string &command)>;

  static constexpr size_t MAX_BODY = 1024;

  void set_page(const uint8_t *data, size_t size) {
    this->page_ = data;
    this->page_size_ = size;
  }
  void set_on_test(TestCallback callback) { this->on_test_ = std::move(callback); }
  /// Called for every GET /api/test, on the ESP32 from another task
  void set_on_test_read(std::function<void()> callback) { this->on_test_read_ = std::move(callback); }
  void set_test(const std::string &json);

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
  std::string get_test_();

  const uint8_t *page_{nullptr};  // gzip
  size_t page_size_{0};
  TestCallback on_test_;
  std::function<void()> on_test_read_;
  Mutex lock_;  // for test_: the ESP32 answers requests in another task
  std::string test_;

#ifdef USE_ESP32
  enum class Job : uint8_t { NONE, WAITING, DONE, ABANDONED };
  std::string body_;
  std::atomic<Job> job_{Job::NONE};
#else
  void answer_(int client);
  int socket_{-1};
#endif
};

}  // namespace esphome::knob_remote
