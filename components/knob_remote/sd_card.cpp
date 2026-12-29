#include "sd_card.h"

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#ifdef USE_KNOB_REMOTE_SD_CARD
#include <driver/sdmmc_host.h>
#include <esp_vfs_fat.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <sdmmc_cmd.h>
#endif
#ifdef USE_HOST
#include <cstdlib>
#endif

namespace esphome::knob_remote {

static const char *const TAG = "knob_remote.sd_card";

void SdCard::start() {
  if (this->state_ == State::TESTING)
    return;
  this->state_ = State::TESTING;
  this->error_ = SdError::NONE;
  this->megabytes_ = 0;
#ifdef USE_KNOB_REMOTE_SD_CARD
  static constexpr uint32_t STACK = 8192;  // FATFS keeps the long file names there
  const BaseType_t created = xTaskCreate(
      [](void *arg) {
        auto *card = static_cast<SdCard *>(arg);
        card->error_ = card->run_();
        card->done_ = true;
        vTaskDelete(nullptr);
      },
      "sd_card_test", STACK, this, 1, nullptr);
  if (created != pdPASS) {
    ESP_LOGE(TAG, "No memory for the test");
    this->error_ = SdError::CARD;
    this->done_ = true;
  }
#else
  this->error_ = this->run_();
  this->done_ = true;
#endif
}

bool SdCard::loop() {
  if (!this->done_.exchange(false))
    return false;
  this->state_ = this->error_ == SdError::NONE ? State::PASSED : State::FAILED;
  if (this->state_ == State::PASSED) {
    ESP_LOGI(TAG, "Wrote, read and deleted a file of %u bytes", static_cast<unsigned>(SdFile::SIZE));
  } else {
    ESP_LOGW(TAG, "The test failed: %s", ERROR_KEYS[static_cast<uint8_t>(this->error_)]);
  }
  return true;
}

#ifdef USE_KNOB_REMOTE_SD_CARD

SdError SdCard::run_() {
  static constexpr const char *FOLDER = "/sd_test";
  sdmmc_host_t host = SDMMC_HOST_DEFAULT();
  sdmmc_slot_config_t slot = SDMMC_SLOT_CONFIG_DEFAULT();
  slot.clk = static_cast<gpio_num_t>(this->pins_.clk);
  slot.cmd = static_cast<gpio_num_t>(this->pins_.cmd);
  slot.d0 = static_cast<gpio_num_t>(this->pins_.data[0]);
  slot.d1 = static_cast<gpio_num_t>(this->pins_.data[1]);
  slot.d2 = static_cast<gpio_num_t>(this->pins_.data[2]);
  slot.d3 = static_cast<gpio_num_t>(this->pins_.data[3]);
  slot.width = 4;
  slot.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;  // helps the resistors of the board
  esp_vfs_fat_mount_config_t mount{};
  mount.format_if_mount_failed = false;
  mount.max_files = 1;

  sdmmc_card_t *card = nullptr;
  esp_err_t error = esp_vfs_fat_sdmmc_mount(FOLDER, &host, &slot, &mount, &card);
  if (error != ESP_OK) {
    ESP_LOGW(TAG, "Cannot open the card: %s", esp_err_to_name(error));
    if (error == ESP_ERR_TIMEOUT)
      return SdError::NO_CARD;
    return error == ESP_FAIL ? SdError::FORMAT : SdError::CARD;  // ESP_FAIL: the card answers, but has no FAT
  }
  this->megabytes_ = static_cast<uint64_t>(card->csd.capacity) * card->csd.sector_size / 1000000;
  const SdError result = SdFile::test(FOLDER, random_uint32());
  error = esp_vfs_fat_sdcard_unmount(FOLDER, card);
  if (error != ESP_OK)
    ESP_LOGW(TAG, "Cannot close the card: %s", esp_err_to_name(error));
  return result;
}

#else

SdError SdCard::run_() {
#ifdef USE_HOST
  const char *folder = getenv("KNOB_REMOTE_SD");
  if (folder != nullptr) {
    this->megabytes_ = 32000;
    return SdFile::test(folder, random_uint32());
  }
#endif
  return SdError::NO_CARD;
}

#endif

}  // namespace esphome::knob_remote
