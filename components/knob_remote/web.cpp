#include "web.h"

#include "esphome/components/json/json_util.h"
#include "esphome/core/log.h"

#ifndef USE_ESP32
#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdlib>
#include <cstring>
#endif

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.web";

void Web::set_answer(Api api, const std::string &json) {
  LockGuard guard(this->lock_);
  this->parts_[api].answer = json;
}

void Web::set_recording(const uint8_t *data, size_t size) {
  LockGuard guard(this->lock_);
  this->recording_ = {data, size};
}

Web::File Web::get_recording_() {
  LockGuard guard(this->lock_);
  return this->recording_;
}

std::string Web::get_answer_(size_t api) {
  if (this->parts_[api].on_read)
    this->parts_[api].on_read();
  LockGuard guard(this->lock_);
  return this->parts_[api].answer;
}

std::string Web::post_(size_t api, const std::string &body, bool &ok) {
  ok = true;
  if (api != CONFIG) {
    this->parts_[api].on_command(body);
    return "{\"ok\":true}";
  }
  const std::vector<ConfigError> errors = this->on_apply_(body);
  ok = errors.empty();
  return json::build_json([&](JsonObject root) {
    if (ok) {
      root["ok"] = true;
      return;
    }
    JsonArray list = root["errors"].to<JsonArray>();
    for (const auto &error : errors) {
      JsonObject item = list.add<JsonObject>();
      item["where"] = error.where;
      item["code"] = error.code;
    }
  });
}

#ifdef USE_ESP32

void Web::setup() {
  web_server_base::global_web_server_base->init();
  web_server_base::global_web_server_base->add_handler(this);
}

bool Web::canHandle(AsyncWebServerRequest *request) const {
  char buffer[AsyncWebServerRequest::URL_BUF_SIZE];
  const StringRef url = request->url_to(buffer);
  if (request->method() == HTTP_GET)
    return url == "/" || find_api_(url) < APIS || (url == SCREEN_PATH && this->screen_ != nullptr) || url == RECORDING_PATH;
  return request->method() == HTTP_POST && this->takes_commands_(find_api_(url));
}

void Web::handleBody(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  // One request at a time, because the ESP32 server has a single task
  if (index == 0) {
    this->body_.clear();
    if (total <= MAX_BODY)
      this->body_.reserve(total);
  }
  if (total <= MAX_BODY)
    this->body_.append(reinterpret_cast<const char *>(data), len);
}

void Web::handleRequest(AsyncWebServerRequest *request) {
  char buffer[AsyncWebServerRequest::URL_BUF_SIZE];
  const StringRef url = request->url_to(buffer);
  if (url == "/") {
    AsyncWebServerResponse *response = request->beginResponse(200, "text/html", this->page_, this->page_size_);
    response->addHeader("Content-Encoding", "gzip");
    response->addHeader("Cache-Control", "no-cache");
    request->send(response);
    return;
  }
  if (url == SCREEN_PATH) {
    AsyncWebServerResponse *response =
        request->beginResponse(200, "application/octet-stream", this->screen_, this->screen_size_);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
    return;
  }
  if (url == RECORDING_PATH) {
    const File file = this->get_recording_();
    if (file.data == nullptr) {
      request->send(404);
      return;
    }
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", file.data, file.size);
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
    return;
  }
  const size_t api = find_api_(url);
  if (request->method() == HTTP_GET) {
    request->send(request->beginResponse(200, "application/json", this->get_answer_(api)));
    return;
  }

  // The main loop does the work; wait for it here
  if (this->body_.empty() || this->job_.load() == Job::ABANDONED) {
    request->send(this->body_.empty() ? 400 : 503);
    return;
  }
  this->body_api_ = api;
  this->job_ = Job::WAITING;
  for (int i = 0; i < 500 && this->job_.load() == Job::WAITING; i++)
    delay(10);
  Job waiting = Job::WAITING;
  if (this->job_.compare_exchange_strong(waiting, Job::ABANDONED)) {
    request->send(503);
    return;
  }
  request->send(request->beginResponse(this->result_ok_ ? 200 : 422, "application/json", this->result_));
  this->body_.clear();
  this->job_ = Job::NONE;
}

void Web::loop() {
  const Job job = this->job_.load();
  if (job == Job::ABANDONED) {
    this->body_.clear();
    this->job_ = Job::NONE;
  } else if (job == Job::WAITING) {
    this->result_ = this->post_(this->body_api_, this->body_, this->result_ok_);
    Job expected = Job::WAITING;
    if (!this->job_.compare_exchange_strong(expected, Job::DONE))
      this->job_ = Job::NONE;  // nobody waits for the answer any more
  }
}

#else  // Host: only for the simulator

void Web::setup() {
  const char *port_text = getenv("KNOB_REMOTE_PORT");
  const int port = port_text == nullptr ? 8080 : atoi(port_text);
  this->socket_ = ::socket(AF_INET, SOCK_STREAM, 0);
  const int yes = 1;
  setsockopt(this->socket_, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  address.sin_port = htons(port);
  if (::bind(this->socket_, reinterpret_cast<sockaddr *>(&address), sizeof(address)) != 0 ||
      ::listen(this->socket_, 8) != 0) {
    ESP_LOGE(TAG, "Port %d is in use. Choose another with KNOB_REMOTE_PORT", port);
    ::close(this->socket_);
    this->socket_ = -1;
    return;
  }
  ESP_LOGI(TAG, "Web page: http://localhost:%d/", port);
}

void Web::loop() {
  if (this->socket_ < 0)
    return;
  pollfd waiting{this->socket_, POLLIN, 0};
  if (::poll(&waiting, 1, 0) <= 0)
    return;
  const int client = ::accept(this->socket_, nullptr, nullptr);
  if (client < 0)
    return;
  const timeval timeout{1, 0};
  setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  this->answer_(client);
  ::close(client);
}

void Web::answer_(int client) {
  static constexpr size_t MAX_REQUEST = MAX_BODY + 16 * 1024;  // with the headers
  std::string request;
  size_t header_end = std::string::npos, length = 0;
  char chunk[4096];
  while (header_end == std::string::npos || request.size() < header_end + 4 + length) {
    const ssize_t got = ::recv(client, chunk, sizeof(chunk), 0);
    if (got <= 0 || request.size() > MAX_REQUEST)
      return;
    request.append(chunk, got);
    if (header_end == std::string::npos && (header_end = request.find("\r\n\r\n")) != std::string::npos) {
      const char *field = strcasestr(request.c_str(), "\r\ncontent-length:");
      if (field != nullptr && field < request.c_str() + header_end)
        length = strtoul(field + 17, nullptr, 10);
    }
  }

  std::string status = "200 OK", type = "application/json", extra, body;
  const std::string line = request.substr(0, request.find("\r\n"));
  if (line.rfind("GET / ", 0) == 0 || line.rfind("GET /?", 0) == 0) {
    type = "text/html";
    extra = "Content-Encoding: gzip\r\n";
    body.assign(reinterpret_cast<const char *>(this->page_), this->page_size_);
  } else {
    const size_t space = line.find(' '), end = line.find(' ', space + 1);
    const std::string method = line.substr(0, space), path = line.substr(space + 1, end - space - 1);
    const size_t api = find_api_(path);
    if (method == "GET" && path == SCREEN_PATH && this->screen_ != nullptr) {
      type = "application/octet-stream";
      body.assign(reinterpret_cast<const char *>(this->screen_), this->screen_size_);
    } else if (method == "GET" && path == RECORDING_PATH && this->recording_.data != nullptr) {
      body.assign(reinterpret_cast<const char *>(this->recording_.data), this->recording_.size);
    } else if (method == "GET" && api < APIS) {
      body = this->get_answer_(api);
    } else if (method == "POST" && this->takes_commands_(api)) {
      bool ok;
      body = this->post_(api, request.substr(header_end + 4, length), ok);
      if (!ok)
        status = "422 Unprocessable Content";
    } else {
      status = "404 Not Found";
    }
  }
  const std::string answer = "HTTP/1.1 " + status + "\r\nContent-Type: " + type + "\r\n" + extra +
                             "Connection: close\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body;
  for (size_t sent = 0; sent < answer.size();) {
    const ssize_t n = ::send(client, answer.data() + sent, answer.size() - sent, MSG_NOSIGNAL);
    if (n <= 0)
      return;
    sent += n;
  }
}

#endif

}  // namespace esphome::knob_remote
