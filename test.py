"""End-to-end check with a fake mouse. Needs python-evdev and access to /dev/uinput."""
import os, subprocess, tempfile, time
from contextlib import contextmanager
from evdev import InputDevice, UInput, ecodes as e, list_devices

NAME = "sidevol test mouse"

MOUSE = {e.EV_KEY: [e.BTN_LEFT, e.BTN_RIGHT, e.BTN_MIDDLE, e.BTN_SIDE, e.BTN_EXTRA],
         e.EV_REL: [e.REL_X, e.REL_Y, e.REL_WHEEL]}
KEYBOARD = {e.EV_KEY: list(range(1, 128)), e.EV_LED: [e.LED_CAPSL]}

def plug(name=NAME, product=0x7A5E, caps=MOUSE):
    device = UInput(caps, name=name, vendor=0x1209, product=product)
    time.sleep(0.4)
    return device

def copy_of(device):
    """The copy sidevold made; grabbed, to keep the test events away from the desktop."""
    for _ in range(40):
        time.sleep(0.05)
        for path in list_devices():
            try:
                d = InputDevice(path)
            except OSError:
                continue
            if d.name == device.name and d.path != device.device.path:
                d.grab()
                return d
    raise AssertionError("no copy of " + device.name)

@contextmanager
def daemon(*paths, **settings):
    proc = subprocess.Popen(["./sidevold", *paths], env=os.environ | settings, stdout=subprocess.DEVNULL)
    try:
        yield proc
    finally:
        proc.kill()
        proc.wait()

@contextmanager
def sidevol(**settings):
    global fake, clone
    fake = plug()
    with daemon(fake.device.path, **settings) as proc:
        clone = copy_of(fake)
        yield
        fake.close()
        assert proc.wait(2) == 0, "unplugging is a clean exit"

def send(*events):
    for type_, code, value in events:
        fake.write(type_, code, value)
        fake.syn()

def got():
    time.sleep(0.05)
    events = []
    while ev := clone.read_one():
        if ev.type != e.EV_SYN:
            events.append((ev.type, ev.code, ev.value))
    return events

def press(c): return (e.EV_KEY, c, 1)
def release(c): return (e.EV_KEY, c, 0)
def move(y): return (e.EV_REL, e.REL_Y, y)
def slide(x): return (e.EV_REL, e.REL_X, x)
def tap(c): return [press(c), release(c)]
BACK, FWD, UP, DOWN = e.BTN_SIDE, e.BTN_EXTRA, e.KEY_VOLUMEUP, e.KEY_VOLUMEDOWN

with sidevol():
    send(move(5), *tap(e.BTN_LEFT))
    assert got() == [move(5), *tap(e.BTN_LEFT)], "normal use passes through"

    send(press(BACK)); assert got() == [], "side button waits"
    send(release(BACK)); assert got() == tap(BACK), "short click still works"

    send(press(FWD)); time.sleep(0.25)
    assert got() == [press(FWD)], "long hold reaches the desktop"
    send(release(FWD)); assert got() == [release(FWD)]

    send(press(BACK), press(FWD), slide(900), move(-250))
    assert got() == tap(UP) * 2, "forward = volume up, cursor and buttons stay quiet"
    send(move(250)); assert got() == tap(DOWN) * 2, "backward = volume down"
    send(release(BACK), move(3), release(FWD)); assert got() == [move(3)], "no click after the gesture"

    send(press(BACK)); time.sleep(0.25); send(press(FWD))
    assert got() == tap(BACK), "late second button releases the first"
    send(release(FWD), release(BACK)); assert got() == []

    send(*tap(BACK)); assert got() == tap(BACK), "clicks work again afterwards"

with sidevol(DIRECTION="horizontal", SENSITIVITY="20"):
    send(press(BACK), press(FWD), slide(100), move(900))
    assert got() == tap(UP) * 2, "right = volume up, twice as sensitive, vertical ignored"
    send(slide(-50)); assert got() == tap(DOWN), "left = volume down"
    send(release(BACK), release(FWD))

with sidevol(BUTTONS="BTN_EXTRA,BTN_MIDDLE"):
    send(*tap(BACK)); assert got() == tap(BACK), "a button that is not chosen is left alone"
    send(press(e.BTN_MIDDLE)); assert got() == [], "a chosen one waits"
    send(press(FWD), move(-100)); assert got() == tap(UP), "other buttons can be chosen"
    send(release(FWD), release(e.BTN_MIDDLE)); assert got() == []

KEYS = "KEY_A@1209:7a5f,KEY_LEFTCTRL@1209:7a5f"
A, CTRL, C = e.KEY_A, e.KEY_LEFTCTRL, e.KEY_C
mouse, keyboard = plug(), plug("sidevol test keyboard", 0x7A5F, KEYBOARD)
with daemon(mouse.device.path, keyboard.device.path, BUTTONS=KEYS):
    mouse_copy, keyboard_copy = copy_of(mouse), copy_of(keyboard)
    def on(device, copy, *events):
        global fake, clone
        fake, clone = device, copy
        send(*events)
        return got()
    typing = lambda *events: on(keyboard, keyboard_copy, *events)
    assert typing(*tap(C)) == tap(C), "other keys pass through"
    assert typing(press(CTRL), press(C), release(C), release(CTRL)) == [press(CTRL), *tap(C), release(CTRL)], "shortcuts keep their order"
    assert typing(press(A), press(CTRL)) == [], "the chosen keys stay quiet together"
    assert on(mouse, mouse_copy, move(-200), slide(5)) == tap(UP) * 2, "keys on the keyboard, movement on the mouse"
    assert typing(release(CTRL), release(A)) == []
    assert on(mouse, mouse_copy, move(-200), *tap(BACK)) == [move(-200), *tap(BACK)], "the mouse is free again"
    keyboard_copy.set_led(e.LED_CAPSL, 1)
    time.sleep(0.1)
    assert e.LED_CAPSL in keyboard.device.leds(), "the caps lock light reaches the keyboard"
mouse.close(), keyboard.close()

# Watching /dev/input. The buttons are tied to the test mouse, so the real devices are left alone.
with daemon(BUTTONS="BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5e") as proc:
    time.sleep(0.3)
    for _ in range(2):
        fake = plug()
        clone = copy_of(fake)
        send(press(BACK), press(FWD), move(-100))
        assert got() == tap(UP), "a mouse plugged in later works"
        fake.close()  # with both buttons still down
        time.sleep(0.3)
    fake = UInput(MOUSE, name=NAME, vendor=0x1209, product=0x7A5E)
    send(press(e.BTN_MIDDLE))
    time.sleep(0.4)
    assert sum(InputDevice(p).name == NAME for p in list_devices()) == 1, "not taken while a button is down"
    send(release(e.BTN_MIDDLE))
    clone = copy_of(fake)
    assert proc.poll() is None
    fake.close()

def learn(*events):
    mouse, keyboard = plug(), plug("sidevol test keyboard", 0x7A5F, KEYBOARD)
    proc = subprocess.Popen(["./sidevold", "--learn", "/dev/null", mouse.device.path, keyboard.device.path],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    time.sleep(0.3)
    for event in events:
        assert proc.poll() is None, "waits until the buttons are let go"
        device = keyboard if event[0] == e.EV_KEY and event[1] < e.BTN_MISC else mouse
        device.write(*event)
        device.syn()
        time.sleep(0.03)
    out = proc.communicate(timeout=2)
    mouse.close(), keyboard.close()
    return proc.returncode, *out

assert learn(press(BACK), press(FWD), release(BACK), release(FWD)) == (
    0, "BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5e\n", "  1: back\n  2: forward\n"), "both at once"
assert learn(*tap(CTRL), move(3), *tap(CTRL), *tap(e.BTN_LEFT), *tap(e.BTN_MIDDLE)) == (
    0, "KEY_LEFTCTRL@1209:7a5f,BTN_MIDDLE@1209:7a5e\n", "  1: leftctrl\nLeft and right click cannot be used.\n  2: middle\n"), "key and button"
assert learn(*tap(A), press(e.KEY_ESC)) == (1, "", "  1: a\nCancelled, the buttons stay as they were.\n"), "Esc cancels"

with tempfile.TemporaryDirectory() as tmp:
    with open(f"{tmp}/wpctl", "w") as f:
        f.write(f'#!/bin/sh\necho "$@" >> {tmp}/log\n')
    os.chmod(f"{tmp}/wpctl", 0o755)
    with sidevol(VOLUME_STEP="3", PATH=f"{tmp}:{os.environ['PATH']}"):
        send(press(BACK), press(FWD), move(-200)); time.sleep(0.2)
        send(move(100)); time.sleep(0.2)
        assert got() == [], "no volume keys when the amount is set"
        send(release(BACK), release(FWD))
    with open(f"{tmp}/log") as f:
        assert f.read().split("\n")[:-1] == [f"set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ {n}" for n in ("6%+", "3%-")]

for bad in ({"SENSITIVITY": "0"}, {"SENSITIVITY": "fast"}, {"DIRECTION": "up"}, {"VOLUME_STEP": "101"},
            {"BUTTONS": "BTN_SIDE"}, {"BUTTONS": "BTN_SIDE,BTN_SIDE"}, {"BUTTONS": "BTN_LEFT,BTN_SIDE"}, {"BUTTONS": "BTN_SIDE,x"}, {"BUTTONS": "BTN_SIDE,BTN_EXTRA,"},
            {"BUTTONS": "KEY_A,BTN_SIDE"}, {"BUTTONS": "KEY_A@1209,BTN_SIDE"}, {"BUTTONS": "KEY_ESC@1:1,BTN_SIDE"}):
    assert subprocess.run(["./sidevold", "/dev/null"], env=os.environ | bad, stderr=subprocess.DEVNULL).returncode == 2, bad

# The sidevol command, on a copy that writes to a temporary file, with sudo and systemd kept out.
with tempfile.TemporaryDirectory() as tmp:
    conf = f"{tmp}/sidevol.conf"
    with open("sidevol") as f, open("sidevol.conf") as c, open(conf, "w") as out:
        script = f.read().replace("/etc/sidevol.conf", conf).replace("/usr/local/bin/sidevold", f"{tmp}/sidevold")
        out.write(c.read().replace("VOLUME_STEP=0\n", ""))  # a missing line is added
    for name, body in (("id", "echo 0"), ("systemctl", f'echo "$@" >> {tmp}/log'),
                       ("sidevold", f"cat {tmp}/learned")):
        with open(f"{tmp}/{name}", "w") as f:
            f.write(f"#!/bin/sh\n{body}\n")
        os.chmod(f"{tmp}/{name}", 0o755)

    def cli(*args):
        return subprocess.run(["sh", "-c", script, "sidevol", *args], capture_output=True, text=True,
                              env=os.environ | {"PATH": f"{tmp}:{os.environ['PATH']}"})

    for args in (["horizontal"], ["sensitivity", "25"], ["step", "3"]):
        assert cli(*args).returncode == 0, args
    shown = "DIRECTION=horizontal\nSENSITIVITY=25\nBUTTONS=BTN_SIDE,BTN_EXTRA\nVOLUME_STEP=3\n"
    assert cli().stdout.startswith(shown)
    for args in (["help"], ["he"], ["-h"], ["--help"]):
        assert cli(*args).returncode == 0 and "sensitivity <1-100>" in cli(*args).stdout
    for args in (["up"], ["sensitivity"], ["sensitivity", "0"], ["step", "101"], ["step", "2/x"], ["step", ""], ["vertical", "1"]):
        assert cli(*args).returncode == 2, args
    assert cli().stdout.startswith(shown), "wrong input changes nothing"
    with open(f"{tmp}/log") as f:
        assert f.read() == "restart sidevol\n" * 3, "applied right away"
    for args in (["ve"], ["se", "7"], ["st", "0"]):
        assert cli(*args).returncode == 0, args
    assert cli().stdout.startswith("DIRECTION=vertical\nSENSITIVITY=7\nBUTTONS=BTN_SIDE,BTN_EXTRA\nVOLUME_STEP=0\n"), "short forms"
    assert cli("ho").stdout == "DIRECTION=horizontal\n"

    around = "stop sidevol\nstart sidevol\n"
    for learned in (None, "KEY_A@046d:c52b,BTN_MIDDLE\n"):  # the first time nothing gets pressed
        os.remove(f"{tmp}/log")
        if learned:
            with open(f"{tmp}/learned", "w") as f:
                f.write(learned)
        done = cli("ke" if learned else "keybinds")
        assert done.returncode == (0 if learned else 1) and done.stdout.endswith("OK, saved.\n") == bool(learned)
        assert f"BUTTONS={(learned or 'BTN_SIDE,BTN_EXTRA').strip()}\n" in cli().stdout
        with open(f"{tmp}/log") as f:
            assert f.read() == around, "the service comes back either way"

print("ok")
