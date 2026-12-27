"""An ES8389 audio codec without a master clock (MCLK): it makes its clock from BCLK."""

import esphome.codegen as cg
from esphome.components import i2c, microphone
from esphome.components.audio_dac import AudioDac
import esphome.config_validation as cv
from esphome.const import CONF_BITS_PER_SAMPLE, CONF_MIC_GAIN, CONF_MICROPHONE, CONF_SAMPLE_RATE

CODEOWNERS = ["@andy840119"]
DEPENDENCIES = ["i2c"]

es8389_ns = cg.esphome_ns.namespace("es8389")
ES8389 = es8389_ns.class_("ES8389", AudioDac, cg.Component, i2c.I2CDevice)

# dB and the value of the register. It has gaps.
MIC_GAINS = {
    0.0: 0, 3.5: 1, 6.5: 2, 9.5: 3, 12.5: 6, 15.5: 7, 18.5: 8,
    21.5: 9, 24.5: 10, 27.5: 11, 30.5: 12, 33.5: 13, 36.5: 14,
}  # fmt: skip

# Sample rate and bits have to be the same as those of the i2s_audio speaker and microphone, because the clock depends on them
CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(ES8389),
            cv.Optional(CONF_SAMPLE_RATE, default=48000): cv.one_of(16000, 44100, 48000, int=True),
            cv.Optional(CONF_BITS_PER_SAMPLE, default="32bit"): cv.All(
                cv.float_with_unit("bits", "bit"), cv.one_of(16, 32, int=True)
            ),
            # The i2s_audio microphone that gets the sound of this codec
            cv.Optional(CONF_MICROPHONE): cv.use_id(microphone.Microphone),
            cv.Optional(CONF_MIC_GAIN, default="30.5dB"): cv.All(cv.decibel, cv.one_of(*MIC_GAINS)),
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(0x10))
)


async def to_code(config):
    var = await i2c.new_i2c_component(config)
    cg.add(var.set_sample_rate(config[CONF_SAMPLE_RATE]))
    cg.add(var.set_bits_per_sample(config[CONF_BITS_PER_SAMPLE]))
    cg.add(var.set_mic_gain(MIC_GAINS[config[CONF_MIC_GAIN]]))
    if CONF_MICROPHONE in config:
        cg.add(var.set_microphone(await cg.get_variable(config[CONF_MICROPHONE])))
