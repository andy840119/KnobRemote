#include "storage.h"

#include "esphome/core/defines.h"
#include "esphome/core/log.h"

#ifdef USE_ESP32
#include <nvs.h>
#else
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#endif

namespace esphome::knob_remote {

#ifdef USE_ESP32

static const char *const TAG = "knob_remote.storage";
static const char *const NAMESPACE = "knob_remote";
static const char *const KEY = "config";

std::string load_config() {
  nvs_handle_t handle;
  if (nvs_open(NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
    return "";  // nothing saved yet
  std::string json;
  size_t size = 0;
  if (nvs_get_blob(handle, KEY, nullptr, &size) == ESP_OK) {
    json.resize(size);
    if (nvs_get_blob(handle, KEY, json.data(), &size) != ESP_OK)
      json.clear();
  }
  nvs_close(handle);
  return json;
}

bool save_config(const std::string &json) {
  nvs_handle_t handle;
  esp_err_t error = nvs_open(NAMESPACE, NVS_READWRITE, &handle);
  if (error == ESP_OK) {
    error = nvs_set_blob(handle, KEY, json.data(), json.size());
    if (error == ESP_OK)
      error = nvs_commit(handle);
    nvs_close(handle);
  }
  if (error != ESP_OK)
    ESP_LOGE(TAG, "Saving the settings failed: %s", esp_err_to_name(error));
  return error == ESP_OK;
}

#else

static std::string path() {
  const char *path = getenv("KNOB_REMOTE_CONFIG");
  return path == nullptr ? "knob_remote.json" : path;
}

std::string load_config() {
  std::ifstream file(path(), std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

bool save_config(const std::string &json) {
  const std::string temporary = path() + ".tmp";
  {
    std::ofstream file(temporary, std::ios::binary);
    file << json;
    if (!file.good())
      return false;
  }
  return std::rename(temporary.c_str(), path().c_str()) == 0;
}

#endif

}  // namespace esphome::knob_remote
