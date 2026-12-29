// Checks the test of the SD card, with folders and files of this computer.
//
//   g++ -std=c++20 -o /tmp/test_sd_file dev/test_sd_file.cpp && /tmp/test_sd_file

#include <cstdio>
#include <filesystem>
#include <fstream>

#include <unistd.h>

#include "../components/knob_remote/sd_file.h"

using namespace esphome::knob_remote;
namespace fs = std::filesystem;

int main() {
  int failures = 0;
  auto check = [&](const char *name, SdError got, SdError want) {
    if (got == want)
      return;
    printf("FAIL %s: %d, not %d\n", name, static_cast<int>(got), static_cast<int>(want));
    failures++;
  };
  const fs::path folder = fs::temp_directory_path() / ("test_sd_file_" + std::to_string(getpid()));
  fs::create_directory(folder);
  std::ofstream(folder / "photo.jpg") << "of the user";
  const std::string path = folder / SdFile::NAME;

  check("a working card", SdFile::test(folder, 1), SdError::NONE);
  std::ofstream(path) << "left over from a test that was interrupted";
  check("a card with an old test file", SdFile::test(folder, 2), SdError::NONE);
  if (fs::exists(path) || fs::file_size(folder / "photo.jpg") != 11) {
    printf("FAIL the test file has to go, and the others have to stay\n");
    failures++;
  }

  check("write", SdFile::write(path, 3), SdError::NONE);
  if (fs::file_size(path) != SdFile::SIZE) {
    printf("FAIL the size of the file\n");
    failures++;
  }
  check("the same content", SdFile::check(path, 3), SdError::NONE);
  check("the content of another test", SdFile::check(path, 4), SdError::CONTENT);
  {
    std::fstream file(path, std::ios::in | std::ios::out | std::ios::binary);
    file.seekg(SdFile::SIZE - 1);
    const char last = file.get();
    file.seekp(SdFile::SIZE - 1);
    file.put(last ^ 1);
  }
  check("one wrong bit", SdFile::check(path, 3), SdError::CONTENT);
  fs::resize_file(path, SdFile::SIZE - 1);
  check("a file that is too short", SdFile::check(path, 3), SdError::READ);
  fs::remove(path);
  check("no file", SdFile::check(path, 3), SdError::READ);
  check("no folder", SdFile::test(folder / "nothing", 5), SdError::WRITE);
  if (fs::exists("/dev/full"))
    check("a full card", SdFile::write("/dev/full", 6), SdError::WRITE);
  fs::remove_all(folder);
  printf(failures ? "%d failed\n" : "all passed\n", failures);
  return failures != 0;
}
