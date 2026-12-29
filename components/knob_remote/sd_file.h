#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>

namespace esphome::knob_remote {

/// What went wrong, in the order of the test
enum class SdError : uint8_t { NONE, NO_CARD, CARD, FORMAT, WRITE, READ, CONTENT, REMOVE };

/// Writes a small file, reads it again and deletes it. Plain C++, for any folder.
class SdFile {
 public:
  static constexpr const char *NAME = "knobremote-test.tmp";  ///< not a name that a file of the user has
  static constexpr size_t SIZE = 4096;

  /// Every `seed` gives another content, so that an old file does not pass
  static SdError test(const std::string &folder, uint32_t seed) {
    const std::string path = folder + "/" + NAME;
    SdError error = write(path, seed);
    if (error == SdError::NONE)
      error = check(path, seed);
    // Also after an error, so that nothing stays on the card
    if (std::remove(path.c_str()) != 0 && error == SdError::NONE)
      error = SdError::REMOVE;
    return error;
  }

  static SdError write(const std::string &path, uint32_t seed) {
    FILE *file = std::fopen(path.c_str(), "wb");
    if (file == nullptr)
      return SdError::WRITE;
    uint8_t block[BLOCK];
    bool ok = true;
    for (size_t at = 0; at < SIZE && ok; at += BLOCK) {
      for (uint8_t &byte : block)
        byte = next(seed);
      ok = std::fwrite(block, 1, BLOCK, file) == BLOCK;
    }
    // Closing writes the rest, so it can fail too
    ok = std::fclose(file) == 0 && ok;
    return ok ? SdError::NONE : SdError::WRITE;
  }

  static SdError check(const std::string &path, uint32_t seed) {
    FILE *file = std::fopen(path.c_str(), "rb");
    if (file == nullptr)
      return SdError::READ;
    uint8_t block[BLOCK];
    SdError error = SdError::NONE;
    for (size_t at = 0; at < SIZE && error == SdError::NONE; at += BLOCK) {
      if (std::fread(block, 1, BLOCK, file) != BLOCK) {
        error = SdError::READ;
        break;
      }
      for (const uint8_t byte : block) {
        if (byte != next(seed))
          error = SdError::CONTENT;
      }
    }
    std::fclose(file);
    return error;
  }

 protected:
  static constexpr size_t BLOCK = 512;
  static_assert(SIZE % BLOCK == 0);

  /// Bytes without a pattern, always the same ones for a seed
  static uint8_t next(uint32_t &seed) {
    seed = seed * 1664525 + 1013904223;
    return seed >> 24;
  }
};

}  // namespace esphome::knob_remote
