// Checks when a picture is sent, so that the screen never reads rows while they are written.
//
//   g++ -std=c++20 -o /tmp/test_beam dev/test_beam.cpp && /tmp/test_beam

#include <algorithm>
#include <cstdio>
#include <initializer_list>

#include "../components/knob_remote/beam.h"

using esphome::knob_remote::Beam;

static constexpr int ROWS = 360, CHUNK = 16;
static constexpr double PERIOD = 16600, WRITE_ROW = 25;  // µs; writing one row at 80 MHz, with some overhead

/// Row by row: is every row written completely before or completely after the screen reads all of them?
/// `pause` is the time between the signal and the first row that the screen reads.
static bool tears(int first, int end, double start, double pause) {
  const double read_row = (PERIOD - pause) / ROWS;
  // The pictures around the start
  for (int picture = -1; picture <= 2; picture++) {
    bool old_row = false, new_row = false;
    for (int row = first; row < end; row++) {
      // A chunk can be written against the direction of reading, so count when all of it is there
      const int chunk_end = std::min(first + ((row - first) / CHUNK + 1) * CHUNK, end);
      const double written = start + (chunk_end - first) * WRITE_ROW;
      const double read = picture * PERIOD + pause + row * read_row;
      (written <= read ? new_row : old_row) = true;
    }
    if (old_row && new_row)
      return true;
  }
  return false;
}

int main() {
  int failures = 0, cases = 0;
  double longest = 0;
  Beam beam(ROWS);
  beam.set(1000000, static_cast<uint32_t>(PERIOD));
  for (double pause : {450.0, 700.0, 1000.0}) {
    for (int first = 0; first < ROWS; first += 20) {
      for (int end = first + 20; end <= ROWS; end += 20) {
        for (uint32_t now = 0; now < PERIOD; now += 97) {
          const uint32_t wait = beam.wait(first, end, 1000000 + now);
          longest = wait > longest ? wait : longest;
          cases++;
          if (tears(first, end, now + wait, pause) && failures++ < 10)
            printf("FAIL rows %d to %d at %u us, wait %u, pause %.0f\n", first, end, now, wait, pause);
        }
      }
    }
  }
  if (beam.is_running(1000000 + 4 * 16600) || !beam.is_running(1000000 + 16600)) {
    printf("FAIL is_running\n");
    failures++;
  }
  // The signal was at 1000000. A row in the middle is read half a period later.
  const uint32_t middle = 1000000 + static_cast<uint32_t>(PERIOD) / 2;
  if (beam.first_picture(ROWS / 2, middle - 10) != 0 || beam.first_picture(ROWS / 2, middle + 10) != 1 ||
      beam.first_picture(0, middle) != 1 || beam.first_picture(0, 1000000 - 10) != 0 ||
      beam.first_picture(ROWS / 2, middle + 16600 + 10) != 2) {
    printf("FAIL first_picture\n");
    failures++;
  }
  printf("%d cases, %d failures, longest wait %.1f ms\n", cases, failures, longest / 1000);
  return failures != 0;
}
