"""The battery level, calculated from a voltage.

For boards without a sensor for the battery level, but with an ADC that measures the voltage of the battery.
A sensor for the battery level is better, if the board has one.
"""

import esphome.codegen as cg
from esphome.components import sensor
from esphome.components.knob_remote import KnobRemote
import esphome.config_validation as cv

DEPENDENCIES = ["knob_remote", "sensor"]

CONF_BATTERY_EMPTY_VOLTAGE = "battery_empty_voltage"
CONF_BATTERY_FULL_VOLTAGE = "battery_full_voltage"
CONF_BATTERY_VOLTAGE = "battery_voltage"
CONF_KNOB_REMOTE_ID = "knob_remote_id"

# Below this the device does not run, and above it the voltage is that of USB (knob_remote/battery.h)
BATTERY_VOLTAGE = cv.All(cv.voltage, cv.Range(min=2.5, max=4.4))
MIN_RANGE = 0.1


def _check_range(config):
    empty, full = config[CONF_BATTERY_EMPTY_VOLTAGE], config[CONF_BATTERY_FULL_VOLTAGE]
    if full - empty < MIN_RANGE - 1e-6:
        raise cv.Invalid(
            f"{CONF_BATTERY_FULL_VOLTAGE} ({full:.2f} V) has to be at least {MIN_RANGE} V above "
            f"{CONF_BATTERY_EMPTY_VOLTAGE} ({empty:.2f} V)"
        )
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(CONF_KNOB_REMOTE_ID): cv.use_id(KnobRemote),
            # The voltage of the battery in V, from any sensor
            cv.Required(CONF_BATTERY_VOLTAGE): cv.use_id(sensor.Sensor),
            # 0 % and 100 % of a usual battery. A calibration counts instead of them, and ends at the one for 0 %.
            cv.Optional(CONF_BATTERY_EMPTY_VOLTAGE, default="3.30V"): BATTERY_VOLTAGE,
            cv.Optional(CONF_BATTERY_FULL_VOLTAGE, default="4.18V"): BATTERY_VOLTAGE,
        }
    ),
    _check_range,
)


async def to_code(config):
    remote = await cg.get_variable(config[CONF_KNOB_REMOTE_ID])
    voltage = await cg.get_variable(config[CONF_BATTERY_VOLTAGE])
    cg.add(remote.set_battery_voltage(voltage, config[CONF_BATTERY_EMPTY_VOLTAGE], config[CONF_BATTERY_FULL_VOLTAGE]))
