"""Voltage at a pin of the ESP32-S31.

Use this until ESPHome's own `adc` can do it: it calls adc_cali_raw_to_voltage(), which ESP-IDF refuses for this chip,
and then takes the raw value for one of 12 bits. That gives more than 100 V.
"""

from esphome import pins
import esphome.codegen as cg
from esphome.components import sensor
from esphome.components.esp32 import (
    VARIANT_ESP32S31,
    add_idf_sdkconfig_option,
    include_builtin_idf_component,
    only_on_variant,
)
import esphome.config_validation as cv
from esphome.const import CONF_PIN, DEVICE_CLASS_VOLTAGE, STATE_CLASS_MEASUREMENT, UNIT_VOLT

CODEOWNERS = ["@andy840119"]

CONF_SAMPLES = "samples"

VoltageSensor = cg.esphome_ns.namespace("esp32s31_adc").class_("VoltageSensor", sensor.Sensor, cg.PollingComponent)

CONFIG_SCHEMA = cv.All(
    sensor.sensor_schema(
        VoltageSensor,
        unit_of_measurement=UNIT_VOLT,
        accuracy_decimals=2,
        device_class=DEVICE_CLASS_VOLTAGE,
        state_class=STATE_CLASS_MEASUREMENT,
    )
    .extend(
        {
            cv.Required(CONF_PIN): pins.internal_gpio_input_pin_number,
            cv.Optional(CONF_SAMPLES, default=8): cv.int_range(min=1, max=255),
        }
    )
    .extend(cv.polling_component_schema("60s")),
    only_on_variant(supported=[VARIANT_ESP32S31]),
)


async def to_code(config):
    include_builtin_idf_component("esp_adc")
    # The reading runs in the task for calls from the other core, whose 1 KB would be tight
    add_idf_sdkconfig_option("CONFIG_ESP_IPC_TASK_STACK_SIZE", 2048)
    var = await sensor.new_sensor(config)
    await cg.register_component(var, config)
    cg.add(var.set_pin(config[CONF_PIN]))
    cg.add(var.set_samples(config[CONF_SAMPLES]))
