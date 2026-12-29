"""Tests the simulator from the outside: test screen, web page API, touch and knob.

It turns the knob with the arrow keys, touches the window with the mouse, and checks what the web page gets.
Needs Linux with Xvfb, xdotool and ImageMagick.

    esphome compile dev/simulator.yaml
    python dev/test_simulator.py <path of the compiled program> [folder for screenshots]
"""

import asyncio
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import urllib.error
import urllib.request

DISPLAY = ":97"
WEB = "http://localhost:8097"
ENV = {**os.environ, "DISPLAY": DISPLAY, "KNOB_REMOTE_PORT": "8097"}


def do(*args):
    subprocess.run(["xdotool", *map(str, args)], env=ENV, check=True)


async def turn(steps, gap=0.03):
    for _ in range(abs(steps)):
        do("key", "Right" if steps > 0 else "Left")
        await asyncio.sleep(gap)


async def press(x, y):
    do("mousemove", x, y, "mousedown", 1)


async def release():
    do("mouseup", 1)
    await asyncio.sleep(0.1)


async def tap(x, y):
    await press(x, y)
    await asyncio.sleep(0.12)
    await release()


async def swipe(dx, dy, hold=0.0):
    await press(180, 180)
    await asyncio.sleep(0.05 + hold)
    for i in range(1, 6):
        do("mousemove", 180 + dx * i // 5, 180 + dy * i // 5)
        await asyncio.sleep(0.02)


async def web(path, body=None):
    def request():
        data = None if body is None else (body if isinstance(body, bytes) else json.dumps(body).encode())
        try:
            with urllib.request.urlopen(urllib.request.Request(WEB + path, data, {"Content-Type": "application/json"}), timeout=5) as answer:
                return answer.status, answer.read()
        except urllib.error.HTTPError as error:
            return error.code, error.read()

    return await asyncio.to_thread(request)


async def run(program, shots):
    failures = []

    def check(name, got, want):
        ok = got == want
        print("ok  " if ok else "FAIL", name, "" if ok else f"\n     got  {got}\n     want {want}", flush=True)
        if not ok:
            failures.append(name)

    async def shot(name):
        if shots:
            await asyncio.sleep(0.12)
            subprocess.run(["import", "-window", "root", "-crop", "360x360+0+0", "+repage", str(shots / f"{name}.png")], env=ENV, check=True)

    async def settle(seconds=0.35):
        await asyncio.sleep(seconds)

    async def state():
        await settle()
        return json.loads((await web("/api/test"))[1])

    # ---- The test runs from the start
    await shot("start")
    check("the page is served", (await web("/"))[0], 200)
    first = await state()
    check("the test starts with the device", [event[2:4] for event in first["events"]], [["reset", ""]])
    tabs = ["knob", "touch", "display", "vibration", "speaker", "microphone", "lights", "battery"]
    check("it starts with the knob, and has every test", (first["tab"], first["tabs"]), ("knob", tabs))
    check("another address is refused", (await web("/api/config"))[0], 404)

    # ---- Knob, touch and vibration
    await turn(3)
    await turn(-1)
    await settle()
    await shot("knob")
    await web("/api/test", b"show touch")
    await shot("touch")
    await swipe(80, 0)
    await release()
    await tap(180, 180)
    await press(120, 250)
    await settle(0.7)
    await shot("hold")
    x, y = (await state())["touch"]
    check("the test shows where the finger is", abs(x - 120) <= 1 and abs(y - 250) <= 1, True)  # the driver rounds
    await release()
    await web("/api/test", b"vibrate_long")
    now = await state()
    check("the test counts steps", (now["position"], now["right"], now["left"]), (2, 3, 1))
    check("the finger is gone", "touch" in now, False)
    kinds = [(kind, detail) for _, _, kind, detail, _ in now["events"] if kind not in ("step", "touch")]
    check("the test shows gestures", kinds, [
        ("reset", ""), ("swipe", "right"), ("tap", ""), ("hold", ""), ("hold_release", ""), ("vibrate", "long")])

    # ---- Press-swipe, and an unknown command
    await press(180, 180)
    await settle(0.7)
    do("mousemove", 180, 80)
    await settle(0.1)
    await release()
    await web("/api/test", b"oops")
    kinds = [(kind, detail) for _, _, kind, detail, _ in (await state())["events"] if kind != "touch"]
    check("press-swipe", kinds[-3:], [("hold", ""), ("press_swipe", "up"), ("hold_release", "")])

    async def debug(**command):
        if command:
            await web("/api/debug", command)
            await settle()
        return json.loads((await web("/api/debug"))[1])

    # ---- The other tests
    await web("/api/test", b"show display")
    await web("/api/test", b"display speed knob")
    before = (await state())["display"]
    check("the screen test starts with the indicator", (before["pattern"], before["speed"]), ("indicator", "knob"))
    await turn(8)
    now = (await state())["display"]
    check("the knob moves the pattern", (now["place"] - before["place"]) % 1000 in range(266, 268), True)
    await shot("display-indicator")
    for pattern in ("bar_x", "bar_y", "checker", "lines", "gradient", "red"):
        await web("/api/test", f"display pattern {pattern}".encode())
        check(f"pattern {pattern}", (await state())["display"]["pattern"], pattern)
        await shot(f"display-{pattern}")
    await web("/api/test", b"display from_bottom 0")
    check("an option changes", (await state())["display"]["from_bottom"], False)
    await web("/api/test", b"display pattern indicator")
    await web("/api/test", b"display speed fast")
    first_place = (await state())["display"]["place"]
    check("the pattern moves by itself", (await state())["display"]["place"] != first_place, True)
    await web("/api/test", b"display limit 10")
    await web("/api/test", b"display brightness 40")
    await web("/api/test", b"display brightness 0")
    await debug(monitor={"fps": True})
    await settle(3.2)
    check("the pictures per second are limited", (await debug())["measured"]["pictures"] in range(8, 13), True)
    await debug(monitor={"fps": False})
    now = (await state())["display"]
    check("the test has nothing about the speed", {"fps", "pictures", "torn"} & now.keys(), set())
    check("the brightness changes, but not to nothing", now["brightness"], 40)
    await shot("display-fps")
    await web("/api/test", b"show vibration")
    await web("/api/test", b"vibrate_short")
    await shot("vibration")
    await web("/api/test", b"show speaker")
    await shot("speaker")
    check("the LEDs belong to their own test", "lights" in await state(), False)
    await web("/api/test", b"show microphone")
    now = await state()
    await shot("microphone")
    check("the microphones run", (now["tab"], now["microphone"]["state"]), ("microphone", "running"))
    await web("/api/test", b"show lights")
    await web("/api/test", b"lights green")
    check("all LEDs in one colour", (await state())["lights"]["mode"], "green")
    await shot("lights-green")
    await web("/api/test", b"lights one_by_one")
    await settle(0.6)
    check("one LED after the other", (await state())["lights"]["current"], 2)
    await shot("lights-one-by-one")
    await web("/api/test", b"show battery")
    check("the battery", (await state())["battery"], {"state": "battery", "mv": 3870, "percent": 60})
    await shot("battery")
    await web("/api/test", b"show lights")
    await web("/api/test", b"show nothing")
    check("an unknown test changes nothing", (await state())["tab"], "lights")
    await web("/api/test", b"show knob")
    now = await state()
    check("back to the knob", (now["tab"], now["position"], "microphone" in now, "lights" in now), ("knob", 10, False, False))

    # ---- Debug menu
    async def pictures():
        await web("/api/test", b"show display")
        await web("/api/test", b"display speed knob")
        await settle(3.2)  # a whole second is counted, and the answer is made once in a second
        return (await debug())["measured"]["pictures"]

    now = await debug(monitor={"chart": True, "cpu": True})
    check("the charts need the fps", now["monitor"], {"fps": False, "chart": False, "cpu": False})
    check("nothing is measured before", "measured" in now, False)
    check("the picture can be read", len((await web("/api/screen"))[1]), 360 * 360 * 2)
    await debug(monitor={"fps": True})
    check("a still picture is not drawn again", await pictures() < 5, True)
    await settle(1)
    now = await debug()
    # The test of the screen shows its own fps, every second
    check("the page says that hardly anything is drawn", (now["redraw"], now["measured"]["pictures"] <= 2), (False, True))
    await shot("debug-fps-resting")
    await debug(redraw=True)
    check("only when it is chosen, it is drawn all the time", await pictures() > 20, True)
    check("the page says so", (await debug())["measured"]["pictures"] > 20, True)
    await shot("debug-fps")
    await web("/api/test", b"show knob")
    await debug(monitor={"chart": True, "cpu": True})
    check("a recording starts", (await debug(record=2))["recording"], "running")
    await turn(1)
    await swipe(80, 0)
    await release()
    await settle(2.5)
    now = await debug()
    check("and ends", now["recording"], "done")
    check("the speed is measured", now["measured"]["movement"]["pictures"] > 5 and now["measured"]["movement"]["draw"] > 0, True)
    status, body = await web("/api/debug/recording")
    rows = json.loads(body)["rows"]
    check("it has the pictures, the processor and what was done",
          (status, {row[0] for row in rows} >= {"start", "picture", "cpu", "turn", "touch", "finger", "end"}), (200, True))
    check("each picture has its times", all(len(row) == 9 and all(value >= 0 for value in row[1:]) for row in rows if row[0] == "picture"), True)
    await shot("debug-charts")
    check("without the fps, there are no charts", (await debug(monitor={"fps": False}))["monitor"], {"fps": False, "chart": False, "cpu": False})
    check("without anything to measure, there are no results", "measured" in await debug(redraw=False), False)
    await shot("debug-off")
    # Two pictures take turns. Each must have what was drawn into the other one.
    for steps in (1, 1, -1, 1):
        await turn(steps)
        await asyncio.sleep(0.05)
    await settle(1)
    above = 360 * 250 * 2  # the text below moves
    parts = set()
    for _ in range(6):  # of both
        parts.add((await web("/api/screen"))[1][:above])
        await asyncio.sleep(0.07)
    await debug(monitor={"fps": True})
    await debug(monitor={"fps": False})
    await settle(0.5)
    check("drawn in parts, it looks as drawn at once", parts == {(await web("/api/screen"))[1][:above]}, True)

    # ---- Count again
    await web("/api/test")  # the test makes new answers only while a page asks for them, and the debug menu has its own
    await web("/api/test", b"reset")
    now = await state()
    check("counting starts again", (now["position"], now["right"], now["left"]), (0, 0, 0))

    # ---- The test goes on without a page, and the page then gets what happened meanwhile
    await settle(11)
    await turn(-2)
    await shot("after-a-pause")
    await web("/api/test")
    check("the test does not end by itself", (await state())["position"], -2)

    # ---- A full log is more than the 5 KB that ESPHome's own JSON functions can send
    for _ in range(160):
        await web("/api/test", b"vibrate_long")
    check("a full log arrives", len((await state())["events"]), 150)
    return failures


def start(program, folder):
    return subprocess.Popen([program], env={**ENV, "ESPHOME_PREFDIR": folder},
                            stdout=open(f"{folder}/log.txt", "a"), stderr=subprocess.STDOUT)


async def wait_until_ready():
    for _ in range(100):
        try:
            await web("/api/test")
            break
        except urllib.error.URLError:
            await asyncio.sleep(0.1)
    await asyncio.sleep(0.5)  # for the first screen


async def main():
    program = str(Path(sys.argv[1]).resolve())
    shots = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else None
    if shots:
        shots.mkdir(parents=True, exist_ok=True)
    screen = subprocess.Popen(["Xvfb", DISPLAY, "-screen", "0", "360x360x24"], stderr=subprocess.DEVNULL)
    with tempfile.TemporaryDirectory() as folder:
        await asyncio.sleep(1)
        device = start(program, folder)
        try:
            await wait_until_ready()
            failures = await run(program, shots)
        finally:
            device.kill()
            screen.terminate()
            if shots:
                (shots / "log.txt").write_text(Path(f"{folder}/log.txt").read_text())
    print(f"{len(failures)} failed" if failures else "All passed")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(asyncio.run(main()))
