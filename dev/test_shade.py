"""Tests the pull-down shade: its items, the timers and the settings of the device, with the helpers of test_simulator.py.

    python dev/test_shade.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import json
import subprocess
import sys

from test_simulator import BATTERY, ENV, FakeHomeAssistant, drag, flick, main, press, release, tap, turn, web

NOODLES, FREE, EGG = "s2", "s3", "s4"


def timer(id, name="", seconds=None, icon="", hue=None):
    return {"id": id, "type": "timer", "name": name, "icon": icon, "hue": hue, "seconds": seconds}


PAGE = {
    "id": "p1", "name": "臥室", "hue": 45, "info_control": "c1",
    "panels": [{"id": "n1", "name": "Panel 1", "controls": [
        {"id": "c1", "type": "button", "name": "電影模式", "icon": "movie-open", "hue": None,
         "layout": {"type": "center", "angle": 0, "width": 60}, "action": {"name": "", "entity": "script.movie", "data": {}}}]}],
}


def settings(shade=None, steps=None, **system):
    return {
        "version": 1,
        "system": {"ux": "normal", "brightness": 80, "screen_timeout": 60, "vibration": True, **system},
        "theme": {"hue": 210}, "pages": [PAGE], **({} if shade is None else {"shade": shade}),
        **({} if steps is None else {"timer": {"steps": [{"until": until, "step": step} for until, step in steps]}}),
    }


SHADE = [
    {"id": "s1", "type": "settings"},
    timer(NOODLES, "泡麵", 300, "noodles", 30),
    timer(FREE),
    timer(EGG, seconds=3, icon="egg-outline", hue=60),
    {"id": "s5", "type": "sound"},
    {"id": "s6", "type": "screen_off"},
]


async def run(program, shots):
    failures = []

    def check(name, got, want):
        ok = got == want
        print("ok  " if ok else "FAIL", name, "" if ok else f"\n     got  {got}\n     want {want}", flush=True)
        if not ok:
            failures.append(name)

    async def shot(name, wait=0.6):
        await asyncio.sleep(wait)
        if shots:
            subprocess.run(["import", "-window", "root", "-crop", "360x360+0+0", "+repage", str(shots / f"{name}.png")], env=ENV, check=True)

    async def move(steps):
        """One item after the other, slowly enough for the end of the list"""
        await turn(steps, 0.08)
        await asyncio.sleep(0.5)

    async def system():
        return json.loads((await web("/api/config"))[1])["system"]

    ha = FakeHomeAssistant()
    await ha.connect()

    # ---- Which items there are
    status, body = await web("/api/config", settings([{"id": "x", "type": "teapot"}]))
    check("an unknown item is refused", (status, json.loads(body)["errors"]), (422, [{"where": "x", "code": "type_unknown"}]))
    status, body = await web("/api/config", settings([timer(f"t{i}") for i in range(11)]))
    check("too many items are refused", (status, json.loads(body)["errors"]), (422, [{"where": "", "code": "too_many_shade_items"}]))
    for name, steps in {"that go back": [(60, 10), (30, 5)], "longer than their part": [(60, 90)], "of nothing": []}.items():
        status, body = await web("/api/config", settings([], steps))
        check(f"steps {name} are refused", (status, json.loads(body)["errors"]), (422, [{"where": "", "code": "timer_steps_invalid"}]))
    check("without any item", (await web("/api/config", settings([])))[0], 200)
    await flick(0, 100)
    await shot("shade-only-settings")
    await flick(0, -100)
    check("the items are accepted", (await web("/api/config", settings(SHADE)))[0], 200)

    # ---- From the web page
    post = lambda command: web("/api/status", command.encode())
    await post(f"shade {FREE}")
    await shot("web-shade-timer")
    await tap(180, 180)
    await asyncio.sleep(0.3)
    await post(f"shade {NOODLES}")  # also closes what is open
    await shot("web-shade-other")
    await post("shade new")  # not applied yet
    await shot("web-shade-unknown")
    await post("shade close")
    await shot("web-shade-closed")

    # ---- All settings
    await flick(0, 100)
    await shot("shade-settings")
    await tap(180, 180)
    await shot("menu-brightness")
    await tap(180, 180)
    await turn(-2)
    await shot("menu-brightness-set")
    await tap(180, 330)
    await asyncio.sleep(0.5)
    check("brightness from the list", (await system())["brightness"] < 80, True)
    await move(1)
    await shot("menu-screen-off")
    await tap(180, 180)
    await move(1)
    await shot("screen-off")
    check("saved when it closes, not before", (await system())["screen_timeout"], 60)
    await tap(180, 180)
    await asyncio.sleep(0.5)
    check("the time until the screen turns off", (await system())["screen_timeout"], 300)
    await move(1)
    await tap(180, 180)
    await shot("menu-vibration-off")
    check("vibration off", (await system())["vibration"], False)
    await tap(180, 180)
    await asyncio.sleep(0.3)
    check("and on again", (await system())["vibration"], True)
    await drag((180, 220), (180, 130), rest=0.2)  # the finger moves the list too
    await release()
    await shot("menu-volume")
    await tap(180, 180)
    await turn(-4)
    await shot("volume")
    await tap(180, 330)
    await asyncio.sleep(0.5)
    check("volume", 0 < (await system())["volume"] < 70, True)
    await move(1)
    await shot("menu-address")
    await tap(180, 180)
    await shot("address")
    await tap(180, 330)
    await shot("menu-after-address")
    status = json.loads((await web("/api/status"))[1])
    check("the web page learns what was changed", (status["screen_timeout"], status["vibration_on"], status["volume"] < 70), (300, True, True))
    await tap(180, 330)  # Back

    # ---- Timers
    await move(1)
    await shot("shade-timer-named")
    await tap(180, 180)
    await shot("timer-fixed", 1.2)
    await turn(4)
    await shot("timer-more")  # 1 minute more: 15 s for each step below 5 minutes, then 1 minute
    await shot("timer-more-later", 1.2)  # the name is back, the gap is gone
    await turn(1)
    await shot("timer-pushed", 0)
    await shot("timer-more-again")
    await press(110, 170)
    await turn(3)
    await shot("timer-minutes-held")
    await release()
    await asyncio.sleep(0.3)
    await press(250, 170)
    await turn(-7)
    await shot("timer-seconds-held")
    await release()
    await shot("timer-released")
    await tap(180, 180)
    await turn(-1)
    await shot("timer-paused")
    await tap(180, 330)  # Cancel
    await shot("timer-cancelled")  # to choose the time again
    await turn(2)
    await shot("timer-fixed-changed")
    await tap(180, 330)  # Back
    await shot("shade-timer-cancelled")
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await tap(180, 330)  # Home
    await shot("home-timer-left")
    await turn(1)
    await flick(0, 100)
    await shot("shade-timer-runs")  # it starts with the timer
    await flick(0, -100)
    await asyncio.sleep(0.4)
    await tap(180, 25)
    await shot("timer-from-home")
    await flick(0, 100)
    await shot("shade-over-timer")  # it goes on
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await flick(0, -100)
    await shot("home-again")
    await flick(0, 100)
    await move(1)
    await shot("shade-timer-free")
    await tap(180, 180)
    await shot("timer-free")
    await turn(-6)
    await shot("timer-free-short")
    await turn(16)
    await shot("timer-free-hour")
    await turn(40)
    await shot("timer-free-longest")
    await flick(0, 100)  # it was opened from the shade
    await shot("shade-below-timer")
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await tap(180, 330)  # Back
    await shot("shade-timer-back")  # 5 minutes again
    await tap(180, 180)
    await turn(10)
    await tap(180, 180)
    await shot("timer-free-runs")
    await flick(0, -100)
    await flick(0, 100)
    await asyncio.sleep(0.4)
    await move(2)
    await shot("shade-timer-fixed")
    await tap(180, 180)
    await shot("time-is-up", 3.6)
    await tap(180, 180)
    await shot("after-time-is-up")  # to choose the time again
    await tap(180, 330)
    await shot("shade-after-time-is-up")
    await move(1)
    await shot("shade-volume")
    await move(1)
    await shot("shade-screen-off")
    # New settings leave the timers that run
    noodles = timer(NOODLES, "泡麵計時很長的名字", 2, "noodles", 30)
    await web("/api/config", settings([timer(FREE), noodles], [(3600, 1)]))
    await flick(0, 100)
    await shot("shade-timer-goes-on")
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await tap(180, 330)  # Cancel
    await asyncio.sleep(0.4)
    await tap(180, 180)  # and start again
    await shot("time-is-up-long-name", 2.6)
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await tap(180, 330)
    await asyncio.sleep(0.4)
    await flick(0, -100)

    # ---- The screen turns off by the setting, and Knob UX
    await web("/api/config", settings([{"id": "s1", "type": "settings"}], ux="knob"))
    await flick(0, 100)
    await asyncio.sleep(0.4)
    await tap(60, 100)
    await asyncio.sleep(0.4)
    await move(1)
    await tap(300, 100)
    await move(-2)
    await flick(0, -100)  # one swipe goes back to the list
    await shot("menu-knob-ux")
    check("Knob UX", (await system())["screen_timeout"], 15)
    await flick(0, -100)
    await shot("shade-knob-ux")

    # ---- While the screen is off, nothing is drawn, and the first input only turns it on
    await web("/api/config", settings([{"id": "s1", "type": "vibration"}], screen_timeout=3))
    await flick(0, 100)
    await asyncio.sleep(4)
    await tap(180, 180)
    await shot("screen-on-again")
    check("a tap only turns the screen on", (await system())["vibration"], True)
    await tap(180, 180)
    await asyncio.sleep(0.4)
    check("the next one is used", (await system())["vibration"], False)
    check("nothing is sent to Home Assistant", ha.take(), [])

    # ---- A low battery: the warning, and the one before the device turns off
    await web("/api/config", settings([{"id": "s1", "type": "vibration"}]))
    BATTERY.write_text("3.45")
    await asyncio.sleep(32)
    await shot("battery-low")
    await flick(0, 100)
    await shot("battery-low-closed")  # an input only closes it
    BATTERY.write_text("3.25")
    await asyncio.sleep(32)
    await tap(180, 180)
    await shot("battery-empty")  # and not this one
    await asyncio.sleep(5)
    await shot("battery-empty-off")
    await tap(180, 180)
    await shot("battery-empty-again")
    BATTERY.write_text("4.7")
    await asyncio.sleep(1.5)
    await shot("battery-usb")
    BATTERY.unlink()
    await web("/api/config", settings(SHADE))
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["shade"]) == len(SHADE))))
