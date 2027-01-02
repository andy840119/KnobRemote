#pragma once

#include "esphome/core/component.h"
#include "esphome/core/defines.h"

#if defined(USE_ESP32) && defined(USE_SENSOR)

#include "knob_sensor.h"

namespace esphome::knob_remote {

/// Turns nearly everything off until the knob moves. The device then starts again.
/// A component of its own, because after that start the pins have to be free before the others set them up.
class DeepSleep final : public Component {
 public:
  void set_knob(KnobSensor *knob) { this->knob_ = knob; }
  void set_knob(sensor::Sensor *knob) {}  // of another component, with unknown pins
  void setup() override;
  float get_setup_priority() const override { return setup_priority::BUS + 100.0f; }

  /// Only some pins of a chip can end its deep sleep
  bool is_possible() const;
  /// The knob can rest between two steps, where one of its lines would end the sleep at once. Then only the other one
  /// ends it. Returns only when both would.
  void start();

 protected:
  KnobSensor *knob_{nullptr};
};

}  // namespace esphome::knob_remote

#endif
