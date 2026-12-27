"""The position of a knob with one switch for each direction. See knob_switch.h."""

from esphome import pins
import esphome.codegen as cg
from esphome.components import sensor
from esphome.components.esp32 import include_builtin_idf_component
import esphome.config_validation as cv
from esphome.const import STATE_CLASS_MEASUREMENT

from . import knob_remote_ns

CONF_PIN_DOWN = "pin_down"
CONF_PIN_UP = "pin_up"

KnobSensor = knob_remote_ns.class_("KnobSensor", sensor.Sensor, cg.Component)

CONFIG_SCHEMA = cv.All(
    sensor.sensor_schema(
        KnobSensor,
        unit_of_measurement="steps",
        icon="mdi:rotate-right",
        accuracy_decimals=0,
        state_class=STATE_CLASS_MEASUREMENT,
    )
    .extend(
        {
            cv.Required(CONF_PIN_UP): pins.internal_gpio_input_pin_number,  # low while turning right
            cv.Required(CONF_PIN_DOWN): pins.internal_gpio_input_pin_number,  # low while turning left
        }
    )
    .extend(cv.COMPONENT_SCHEMA),
    cv.only_on_esp32,
)


async def to_code(config):
    include_builtin_idf_component("esp_driver_pcnt")
    var = await sensor.new_sensor(config)
    await cg.register_component(var, config)
    cg.add(var.set_pins(config[CONF_PIN_UP], config[CONF_PIN_DOWN]))
