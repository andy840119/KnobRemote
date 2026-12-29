"""KnobUI: the UI library for a round screen with a knob. It only draws, and knows nothing about Home Assistant.

Used by other components from C++. There is nothing to set in YAML. See README.md.
"""

import esphome.config_validation as cv

CODEOWNERS = ["@andy840119"]
DEPENDENCIES = ["font", "lvgl"]
CONFIG_SCHEMA = cv.Schema({})
