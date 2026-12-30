// Checks the sounds of the device, and writes them as WAV files when there is a folder for them.
//
//   g++ -std=c++20 -o /tmp/test_sounds dev/test_sounds.cpp && /tmp/test_sounds [folder]

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "../components/knob_remote/sounds.h"

using namespace esphome::knob_remote;

static int failures = 0;

static void check(const std::string &name, bool ok) {
  printf("%s %s\n", ok ? "ok  " : "FAIL", name.c_str());
  failures += !ok;
}

static std::vector<int16_t> calculate(Synth &synth, int sound, int volume) {
  std::vector<int16_t> samples;
  synth.start(sound, volume);
  while (!synth.is_over() && samples.size() < 10 * Synth::SAMPLE_RATE)
    samples.push_back(synth.next());
  return samples;
}

static int loudest(const std::vector<int16_t> &samples) {
  int most = 0;
  for (const int16_t sample : samples)
    most = std::max(most, std::abs(sample));
  return most;
}

static void write_wav(const std::string &path, const std::vector<int16_t> &samples) {
  FILE *file = fopen(path.c_str(), "wb");
  const uint32_t size = samples.size() * 2, rate = Synth::SAMPLE_RATE;
  const uint32_t head[] = {0x46464952, size + 36, 0x45564157, 0x20746D66, 16, 0x00010001, rate, rate * 2, 0x00100002, 0x61746164, size};
  fwrite(head, 4, 11, file);
  fwrite(samples.data(), 2, samples.size(), file);
  fclose(file);
}

int main(int count, char **arguments) {
  Synth synth;
  check("an unknown one is not found", find_sound("teapot") == NO_SOUND);
  for (int i = 0; i < static_cast<int>(std::size(SOUNDS)); i++) {
    const std::string id = SOUNDS[i].id;
    const auto samples = calculate(synth, i, 100), quiet = calculate(synth, i, 30);
    check(id + ": found by its id", find_sound(SOUNDS[i].id) == i);
    check(id + ": ends after 0.5 to 3 s", samples.size() > Synth::SAMPLE_RATE / 2 && samples.size() < 3 * Synth::SAMPLE_RATE);
    check(id + ": loud without clipping", loudest(samples) > 15000 && loudest(samples) < 32000);
    check(id + ": the volume is used", loudest(quiet) > 0 && loudest(quiet) < loudest(samples) / 5);
    int jump = 0;
    uint32_t silent = 0;
    for (size_t at = 1; at < samples.size(); at++)
      jump = std::max(jump, std::abs(samples[at] - samples[at - 1]));
    while (silent < samples.size() && samples[silent] == 0)
      silent++;
    check(id + ": no click", jump < 16000);
    check(id + ": the amplifier has time to start", silent >= Synth::BEFORE_MS * Synth::SAMPLE_RATE / 1000);
    if (count > 1)
      write_wav(std::string(arguments[1]) + "/" + id + ".wav", samples);
  }
  printf(failures == 0 ? "All passed\n" : "%d failed\n", failures);
  return failures != 0;
}
