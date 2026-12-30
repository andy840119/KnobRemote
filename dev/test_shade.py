"""Tests the pull-down shade: its items and the settings of the device, with the helpers of test_simulator.py.

    python dev/test_shade.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import json
import subprocess
import sys

from test_simulator import ENV, drag, flick, main, press, release, tap, turn, web

def settings(shade=None, **system):
    return {
        "version": 1,
        "system": {"ux": "normal", "brightness": 80, "screen_timeout": 60, "vibration": True, **system},
        "theme": {"hue": 210}, "pages": [], **({} if shade is None else {"shade": shade}),
    }


SHADE = [
    {"id": "s1", "type": "settings"},
    {"id": "s2", "type": "brightness"},
    {"id": "s3", "type": "vibration"},
    {"id": "s4", "type": "sound"},
    {"id": "s5", "type": "screen_off"},
    {"id": "s6", "type": "address"},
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

    # ---- Which items there are
    status, body = await web("/api/config", settings([{"id": "x", "type": "teapot"}]))
    check("an unknown item is refused", (status, json.loads(body)["errors"]), (422, [{"where": "x", "code": "type_unknown"}]))
    status, body = await web("/api/config", settings([{"id": f"t{i}", "type": "settings"} for i in range(11)]))
    check("too many items are refused", (status, json.loads(body)["errors"]), (422, [{"where": "", "code": "too_many_shade_items"}]))
    check("without any item", (await web("/api/config", settings([])))[0], 200)
    await flick(0, 100)
    await shot("shade-only-settings")
    await flick(0, -100)
    check("the items are accepted", (await web("/api/config", settings(SHADE)))[0], 200)

    # ---- From the web page
    post = lambda command: web("/api/status", command.encode())
    await post("shade s4")
    await shot("web-shade-volume")
    await tap(180, 180)
    await asyncio.sleep(0.3)
    await post("shade s2")  # also closes what is open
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

    # ---- One setting for each item
    await move(1)
    await shot("shade-brightness")
    await tap(180, 180)
    await asyncio.sleep(0.4)
    await flick(0, 100)  # it was opened from the shade
    await shot("shade-below-brightness")
    await move(1)
    await tap(180, 180)
    await shot("shade-vibration-off")
    check("a tap switches it", (await system())["vibration"], False)
    await tap(180, 180)
    await move(1)
    await shot("shade-volume")
    await move(1)
    await shot("shade-screen-off")
    await move(1)
    await tap(180, 180)
    await shot("address-from-shade")
    await tap(180, 330)
    await shot("shade-address")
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
    await web("/api/config", settings(SHADE))
    return failures


if __name__ == "__main__":
    sys.exit(asyncio.run(main(run, lambda config: len(config["shade"]) == len(SHADE))))
