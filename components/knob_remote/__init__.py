"""KnobRemote: a remote control for one room, set up from a web page on the device."""

import gzip
from pathlib import Path

from esphome import automation, pins
import esphome.codegen as cg
from esphome.components import (
    esp32,
    i2c,
    light,
    microphone,
    sensor,
    speaker,
    time as time_,
    touchscreen,
    web_server_base,
)
from esphome.components.font import FONT_CACHE, Font
from esphome.components.lvgl import defines as lvgl_defines, lv_validation
from esphome.components.lvgl.lvcode import LvglComponent
from esphome.components.mipi_spi.display import MipiSpi
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.const import CONF_CLK_PIN, CONF_DATA_PINS, CONF_FILE, CONF_GLYPHS, CONF_ID, CONF_MICROPHONE, CONF_SIZE
from esphome.core import CORE, HexInt
from esphome.helpers import write_file_if_changed

from . import build_texts, glyphs

CODEOWNERS = ["@andy840119"]
DEPENDENCIES = ["api", "font", "lvgl", "network"]


def AUTO_LOAD():
    # The host platform has no web server in ESPHome, so web.cpp brings a small one for the simulator
    return ["json", "knob_ui", "web_server_base"] if CORE.is_esp32 else ["json", "knob_ui"]


CONF_AMPLIFIER_PIN = "amplifier_pin"
CONF_BACKLIGHT = "backlight"
CONF_CHINESE = "chinese"
CONF_CMD_PIN = "cmd_pin"
CONF_COMPLETE_PICTURES = "complete_pictures"
CONF_DEEP_SLEEP_ID = "deep_sleep_id"
CONF_FONTS = "fonts"
CONF_FROM_BOTTOM = "from_bottom"
CONF_ICONS = "icons"
CONF_ICON_DATA_ID = "icon_data_id"
CONF_ICON_NAMES = "icon_names"
CONF_KNOB = "knob"
CONF_LIGHT_RING = "light_ring"
CONF_LIGHT_RING_TOP = "light_ring_top"
CONF_LVGL_ID = "lvgl_id"
CONF_MOTOR = "motor"
CONF_NAMES = "names"
CONF_NUMBERS = "numbers"
CONF_NUMBER_L = "number_l"
CONF_NUMBER_XL = "number_xl"
CONF_ON_VIBRATE = "on_vibrate"
CONF_PAGE_DATA_ID = "page_data_id"
CONF_PULSES_PER_STEP = "pulses_per_step"
CONF_SD_CARD = "sd_card"
CONF_SHADE_ICONS = "shade_icons"
CONF_SIMPLIFIED = "simplified"
CONF_SLEEPING_SCREEN = "sleeping_screen"
CONF_SOUND = "sound"
CONF_SPEAKER = "speaker"
CONF_STEPS = "steps"
CONF_STEPS_PER_TURN = "steps_per_turn"
CONF_TEXT_S = "text_s"
CONF_TEXT_M = "text_m"
CONF_TE_PIN = "te_pin"
CONF_TIME_ID = "time_id"
CONF_TEST_PINS = "test_pins"
CONF_TOUCHSCREEN_ID = "touchscreen_id"
CONF_TOUCH_PIN = "touch_pin"
CONF_VIBRATION = "vibration"

knob_remote_ns = cg.esphome_ns.namespace("knob_remote")
Icon = cg.esphome_ns.namespace("knob_ui").struct("Icon")
KnobRemote = knob_remote_ns.class_("KnobRemote", cg.Component)
DeepSleep = knob_remote_ns.class_("DeepSleep", cg.Component)
SdPins = knob_remote_ns.class_("SdCard").struct("Pins")
MotorI2C = knob_remote_ns.class_("MotorI2C", i2c.I2CDevice)
TurnAction = knob_remote_ns.class_("TurnAction", automation.Action, cg.Parented.template(KnobRemote))

HERE = Path(__file__).parent
TEXT_FONTS = (CONF_TEXT_S, CONF_TEXT_M, CONF_NUMBER_L, CONF_NUMBER_XL)
# One font, or up to two others for the characters that the ones before do not have
FONT_OR_FONTS = cv.All(cv.ensure_list(lv_validation.lv_font), cv.Length(min=1, max=3))


# The chips with an SDMMC interface
SDMMC_VARIANTS = [
    esp32.VARIANT_ESP32,
    esp32.VARIANT_ESP32P4,
    esp32.VARIANT_ESP32S3,
    esp32.VARIANT_ESP32S31,
]


def _gpio_number(value):
    return cv.int_range(min=0, max=63)(str(value).upper().removeprefix("GPIO"))


def _use_web_server(config):
    if CORE.is_esp32:
        web_server_base.add_httpd_clients(2, "knob_remote")
    return config


def _use_lvgl_widgets(config):
    # The screens are drawn from C++, so tell LVGL which widgets to compile
    lvgl_defines.add_lv_use("arc", "label")
    return config


FONTS_TO_FILL = cv.All(cv.ensure_list(cv.use_id(Font)), cv.Length(min=1))

CONFIG_SCHEMA = cv.All(
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(KnobRemote),
            cv.GenerateID(CONF_DEEP_SLEEP_ID): cv.declare_id(DeepSleep),
            cv.GenerateID(CONF_LVGL_ID): cv.use_id(LvglComponent),
            cv.GenerateID(CONF_TOUCHSCREEN_ID): cv.use_id(touchscreen.Touchscreen),
            cv.GenerateID(CONF_ICON_DATA_ID): cv.declare_id(Icon),
            cv.GenerateID(CONF_PAGE_DATA_ID): cv.declare_id(cg.uint8),
            # The interrupt pin of the touchscreen, which is low when it is touched. A plain number, because the pin
            # belongs to the touchscreen. Without it, the chip does not sleep while the screen is off.
            cv.Optional(CONF_TOUCH_PIN): cv.All(cv.only_on_esp32, _gpio_number),
            cv.Optional(CONF_KNOB): cv.use_id(sensor.Sensor),
            cv.Required(CONF_FONTS): cv.Schema(
                {
                    **{cv.Required(name): FONT_OR_FONTS for name in TEXT_FONTS},
                    # Digits in the sizes between number_l and the text, for dates and times
                    cv.Required(CONF_NUMBERS): cv.All(cv.ensure_list(lv_validation.lv_font), cv.Length(min=1)),
                    cv.Required(CONF_ICONS): cv.All(cv.ensure_list(lv_validation.lv_font), cv.Length(min=1)),
                }
            ),
            # Fonts that get their characters while compiling, see glyphs.py
            cv.Required(CONF_GLYPHS): cv.Schema(
                {
                    **{
                        cv.Required(name): FONTS_TO_FILL
                        for name in (CONF_CHINESE, CONF_SIMPLIFIED, CONF_ICONS, CONF_SHADE_ICONS)
                    },
                    cv.Optional(CONF_ICON_NAMES, default=[]): cv.ensure_list(
                        {
                            cv.Required(CONF_FONTS): FONTS_TO_FILL,
                            cv.Required(CONF_NAMES): cv.All([cv.string_strict], cv.Length(min=1)),
                        }
                    ),
                }
            ),
            cv.Optional(CONF_ON_VIBRATE): automation.validate_automation(single=True),
            # A DRV2605 or DRV2605L. Without it, `on_vibrate` has to do the vibrating.
            cv.Optional(CONF_MOTOR): cv.All(
                cv.requires_component("i2c"),
                cv.Schema({cv.GenerateID(): cv.declare_id(MotorI2C)}).extend(i2c.i2c_device_schema(0x5A)),
            ),
            cv.Optional(CONF_VIBRATION, default=False): cv.boolean,
            cv.Optional(CONF_PULSES_PER_STEP, default=1): cv.int_range(min=1, max=16),
            cv.Optional(CONF_STEPS_PER_TURN, default=30): cv.int_range(min=1, max=360),
            # The two lines of the knob, to show what they really do.
            # Plain numbers, because these pins belong to the knob sensor and are only watched here.
            cv.Optional(CONF_TEST_PINS): cv.All(cv.only_on_esp32, [_gpio_number], cv.Length(min=2, max=2)),
            # Collect what LVGL draws, and send it to the screen as one picture. Needs PSRAM.
            cv.Optional(CONF_COMPLETE_PICTURES): cv.Schema(
                {
                    # The refresh signal (TE) of the screen. The screen has to be told to send it.
                    cv.Optional(CONF_TE_PIN): cv.All(cv.only_on_esp32, pins.internal_gpio_input_pin_schema),
                    # True when the screen is mirrored vertically: it then reads the picture from the bottom
                    cv.Optional(CONF_FROM_BOTTOM, default=False): cv.boolean,
                }
            ),
            # The clock in the pull-down shade
            cv.Optional(CONF_TIME_ID): cv.use_id(time_.RealTimeClock),
            # `sound: false` leaves the speaker alone. The pin switches its amplifier on while a sound plays.
            cv.Optional(CONF_SOUND, default=False): cv.boolean,
            cv.Optional(CONF_SPEAKER): cv.All(cv.only_on_esp32, cv.use_id(speaker.Speaker)),
            cv.Optional(CONF_AMPLIFIER_PIN): cv.All(cv.only_on_esp32, pins.gpio_output_pin_schema),
            # Two microphones in stereo. They only run while their test is shown.
            cv.Optional(CONF_MICROPHONE): cv.All(cv.only_on_esp32, cv.use_id(microphone.Microphone)),
            # The light of the screen. Its brightness can be changed while the screen is tested.
            cv.Optional(CONF_BACKLIGHT): cv.All(cv.only_on_esp32, cv.use_id(light.LightState)),
            # The chip of the screen, which sleeps while the screen is off. Only for `bus_mode: quad`.
            cv.Optional(CONF_SLEEPING_SCREEN): cv.All(cv.only_on_esp32, cv.use_id(MipiSpi)),
            # Addressable LEDs. They are only used while their test is shown.
            cv.Optional(CONF_LIGHT_RING): cv.All(cv.only_on_esp32, cv.use_id(light.AddressableLightState)),
            # The LED at the top of the ring, counted from 0. The others follow clockwise.
            cv.Optional(CONF_LIGHT_RING_TOP, default=0): cv.int_range(min=0),
            # The slot for an SD card, on the SDMMC interface. It is only used when its test runs.
            cv.Optional(CONF_SD_CARD): cv.All(
                cv.only_on_esp32,
                esp32.only_on_variant(supported=SDMMC_VARIANTS, msg_prefix="sd_card"),
                cv.Schema(
                    {
                        cv.Required(CONF_CLK_PIN): pins.internal_gpio_output_pin_number,
                        cv.Required(CONF_CMD_PIN): pins.internal_gpio_pin_number,
                        cv.Required(CONF_DATA_PINS): cv.All(
                            [pins.internal_gpio_pin_number], cv.Length(min=4, max=4)
                        ),
                    }
                ),
            ),
        }
    ).extend(cv.COMPONENT_SCHEMA),
    _use_lvgl_widgets,
    _use_web_server,
)


def _font(font_id):
    """The settings of a font"""
    for entry in CORE.config["font"]:
        if entry[CONF_ID].id == font_id.id:
            return entry
    raise cv.Invalid(f"No font with the id {font_id}")


def _fill_fonts(config):
    """Puts the characters into the fonts, before the font component draws them"""
    entries = {entry[CONF_ID].id: entry for entry in fv.full_config.get()["font"]}

    def face(font_ids):
        return FONT_CACHE[entries[font_ids[0].id][CONF_FILE]]

    def fill(font_ids, chars):
        for font_id in font_ids:
            entries[font_id.id][CONF_GLYPHS] = ["".join(chars)]

    lists = config[CONF_GLYPHS]
    chinese, simplified = glyphs.split_chinese(face(lists[CONF_CHINESE]))
    fill(lists[CONF_CHINESE], chinese)
    fill(lists[CONF_SIMPLIFIED], simplified)
    icons = [(lists[name], glyphs.icon_names(name)) for name in (CONF_ICONS, CONF_SHADE_ICONS)]
    icons += [(entry[CONF_FONTS], entry[CONF_NAMES]) for entry in lists[CONF_ICON_NAMES]]
    for font_ids, names in icons:
        try:
            fill(font_ids, glyphs.icon_characters(face(font_ids), names).values())
        except ValueError as error:
            raise cv.Invalid(str(error)) from error


FINAL_VALIDATE_SCHEMA = _fill_fonts


def _build_page():
    """The page is one file, compressed"""
    return gzip.compress((HERE / "web" / "index.html").read_bytes(), mtime=0)


async def to_code(config):
    # Not in the folder of this component, because ESPHome deletes the files there that are not in the repository
    write_file_if_changed(CORE.relative_src_path("knob_remote_texts.h"), build_texts.header())

    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    if CORE.is_esp32:
        # Counts the time of each task, so that the debug menu can show how busy the processor is
        esp32.add_idf_sdkconfig_option("CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS", True)
        # Tells what woke the chip. Only has an effect with `enable_light_sleep` of esp32_power_management.
        esp32.add_idf_sdkconfig_option("CONFIG_PM_LIGHT_SLEEP_CALLBACKS", True)
    cg.add(var.set_lvgl(await cg.get_variable(config[CONF_LVGL_ID])))
    cg.add(var.set_touchscreen(await cg.get_variable(config[CONF_TOUCHSCREEN_ID])))
    if CONF_TOUCH_PIN in config:
        cg.add(var.set_touch_pin(config[CONF_TOUCH_PIN]))
    if CONF_KNOB in config:
        knob = await cg.get_variable(config[CONF_KNOB])
        cg.add(var.set_knob(knob))
        if CORE.is_esp32:
            deep_sleep = cg.new_Pvariable(config[CONF_DEEP_SLEEP_ID])
            await cg.register_component(deep_sleep, {})
            cg.add(deep_sleep.set_knob(knob))
            cg.add(var.set_deep_sleep(deep_sleep))
    if CONF_TIME_ID in config:
        cg.add(var.set_time(await cg.get_variable(config[CONF_TIME_ID])))
    cg.add(var.set_pulses_per_step(config[CONF_PULSES_PER_STEP]))
    cg.add(var.set_steps_per_turn(config[CONF_STEPS_PER_TURN]))
    if motor_config := config.get(CONF_MOTOR):
        motor = cg.new_Pvariable(motor_config[CONF_ID])
        await i2c.register_i2c_device(motor, motor_config)
        cg.add(var.set_motor(motor))
    cg.add(var.set_has_vibration(config[CONF_VIBRATION]))
    if CONF_SPEAKER in config:
        amplifier = cg.nullptr
        if CONF_AMPLIFIER_PIN in config:
            amplifier = await cg.gpio_pin_expression(config[CONF_AMPLIFIER_PIN])
        cg.add(var.set_speaker(await cg.get_variable(config[CONF_SPEAKER]), amplifier, config[CONF_SOUND]))
    if CONF_MICROPHONE in config:
        cg.add(var.set_microphone(await cg.get_variable(config[CONF_MICROPHONE])))
    if CONF_BACKLIGHT in config:
        cg.add(var.set_backlight(await cg.get_variable(config[CONF_BACKLIGHT])))
    if CONF_SLEEPING_SCREEN in config:
        cg.add(var.set_sleeping_screen(await cg.get_variable(config[CONF_SLEEPING_SCREEN])))
    if CONF_LIGHT_RING in config:
        ring = await cg.get_variable(config[CONF_LIGHT_RING])
        cg.add(var.set_light_ring(ring, config[CONF_LIGHT_RING_TOP]))
    if (pictures := config.get(CONF_COMPLETE_PICTURES)) is not None:
        te_pin = cg.nullptr
        if CONF_TE_PIN in pictures:
            te_pin = await cg.gpio_pin_expression(pictures[CONF_TE_PIN])
        cg.add(var.set_complete_pictures(te_pin, pictures[CONF_FROM_BOTTOM]))
    if sd_config := config.get(CONF_SD_CARD):
        # ESPHome leaves these out of the firmware unless a component asks for them
        esp32.require_fatfs()
        esp32.require_vfs_dir()  # also for deleting a file
        for name in ("esp_driver_sdmmc", "sdmmc"):
            esp32.include_builtin_idf_component(name)
        cg.add_define("USE_KNOB_REMOTE_SD_CARD")
        cg.add(
            var.set_sd_card(
                cg.StructInitializer(
                    SdPins,
                    ("clk", sd_config[CONF_CLK_PIN]),
                    ("cmd", sd_config[CONF_CMD_PIN]),
                    ("data", cg.ArrayInitializer(*sd_config[CONF_DATA_PINS])),
                )
            )
        )
    for i, pin in enumerate(config.get(CONF_TEST_PINS, [])):
        cg.add(var.set_test_pin(i, pin))

    fonts = config[CONF_FONTS]
    for name in TEXT_FONTS:
        first, *second = [await cg.get_variable(font_id) for font_id in fonts[name]]
        cg.add(getattr(var, f"set_{name}_font")(first, _font(fonts[name][0])[CONF_SIZE], *second))

    for font_id in fonts[CONF_NUMBERS]:
        cg.add(var.add_number_font(await cg.get_variable(font_id), _font(font_id)[CONF_SIZE]))
    for font_id in fonts[CONF_ICONS]:
        cg.add(var.add_icon_font(await cg.get_variable(font_id), _font(font_id)[CONF_SIZE]))
    names = dict.fromkeys([*glyphs.icon_names(CONF_SHADE_ICONS), *glyphs.icon_names(CONF_ICONS)])
    icons = glyphs.icon_characters(FONT_CACHE[_font(config[CONF_GLYPHS][CONF_ICONS][0])[CONF_FILE]], names)
    rows = [cg.ArrayInitializer(name, char) for name, char in icons.items()]
    cg.add(var.set_icons(cg.static_const_array(config[CONF_ICON_DATA_ID], cg.ArrayInitializer(*rows)), len(rows)))

    page = _build_page()
    cg.add(var.set_web_page(cg.progmem_array(config[CONF_PAGE_DATA_ID], [HexInt(b) for b in page]), len(page)))

    if CONF_ON_VIBRATE in config:
        await automation.build_automation(var.get_vibrate_trigger(), [(cg.bool_, "strong")], config[CONF_ON_VIBRATE])

    # The entities come from the web page, so nothing in the YAML turns these parts of the API on
    cg.add_define("USE_API_HOMEASSISTANT_SERVICES")
    cg.add_define("USE_API_HOMEASSISTANT_STATES")
    # The forecast of the weather is the answer to an action
    cg.add_define("USE_API_HOMEASSISTANT_ACTION_RESPONSES")
    cg.add_define("USE_API_HOMEASSISTANT_ACTION_RESPONSES_ERRORS")
    cg.add_define("USE_API_HOMEASSISTANT_ACTION_RESPONSES_JSON")


@automation.register_action(
    "knob_remote.turn",
    TurnAction,
    cv.maybe_simple_value(
        {
            cv.GenerateID(): cv.use_id(KnobRemote),
            cv.Required(CONF_STEPS): cv.templatable(cv.int_),
        },
        key=CONF_STEPS,
    ),
    synchronous=True,
)
async def turn_to_code(config, action_id, template_arg, args):
    var = cg.new_Pvariable(action_id, template_arg)
    await cg.register_parented(var, config[CONF_ID])
    cg.add(var.set_steps(await cg.templatable(config[CONF_STEPS], args, cg.int_)))
    return var
