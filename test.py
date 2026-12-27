"""End-to-end check with a fake mouse. Needs python-evdev and access to /dev/uinput."""
import os, select, socket, subprocess, tempfile, threading, time
from concurrent.futures import ThreadPoolExecutor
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

with sidevol(BUTTONS="BTN_SIDE"):
    send(press(BACK), move(-20))
    time.sleep(0.25)
    assert got() == [move(-20)], "a single button waits for as long as it is held"
    send(move(-20), release(BACK)); assert got() == [move(-20), *tap(BACK)], "small movements do not count"
    send(press(BACK), move(-300), release(BACK)); assert got() == [move(-300), *tap(BACK)], "a quick click while the mouse moves"
    send(press(BACK)); time.sleep(0.25)
    send(*[slide(60), move(-5)] * 14); assert got() == [slide(60), move(-5)] * 14, "a little drift while going sideways"
    send(move(-60), move(-200)); assert got() == [move(-60), *tap(UP) * 2], "louder"
    send(move(100)); assert got() == tap(DOWN), "quieter"
    send(release(BACK), move(-200)); assert got() == [move(-200)], "no click afterwards"
    send(press(BACK), slide(300), release(BACK)); assert got() == [slide(300), *tap(BACK)], "the other direction is not volume"
    wheel = (e.EV_REL, e.REL_WHEEL, 1)
    for other in ([wheel], tap(e.BTN_LEFT)):
        send(press(BACK), *other, move(-300), release(BACK))
        assert got() == [press(BACK), *other, move(-300), release(BACK)], "combined with something else it is a normal button"
    send(press(FWD), move(-300), release(FWD)); assert got() == [press(FWD), move(-300), release(FWD)], "the other one is free"

# One mouse whose buttons send Ctrl+C and Ctrl+V. It reports those as a keyboard with the same id.
CTRL, C, V = e.KEY_LEFTCTRL, e.KEY_C, e.KEY_V
mouse, extra = plug(), plug("sidevol test extra", caps=KEYBOARD)
with daemon(mouse.device.path, extra.device.path, BUTTONS="KEY_LEFTCTRL+KEY_C@1209:7a5e,KEY_LEFTCTRL+KEY_V@1209:7a5e"):
    mouse_copy, extra_copy = copy_of(mouse), copy_of(extra)
    combo = lambda *events: on(extra, extra_copy, *events)
    assert combo(press(CTRL), press(C)) == [], "a combo waits as a whole"
    assert combo(release(C), release(CTRL)) == [press(CTRL), press(C), release(C), release(CTRL)], "and still copies"
    assert combo(press(CTRL), press(V), release(V), release(CTRL)) == [press(CTRL), *tap(V), release(CTRL)], "the other one pastes"
    assert combo(press(CTRL), press(C), press(V)) == [], "both, sharing one Ctrl"
    assert on(mouse, mouse_copy, move(-100)) == tap(UP)
    assert combo(release(V)) == [] and on(mouse, mouse_copy, move(-100)) == [move(-100)]
    assert combo(release(C), release(CTRL)) == []
    combo(press(CTRL), press(C))
    time.sleep(0.25)
    assert combo() == [press(CTRL), press(C)], "held alone, it arrives late"
    assert combo(press(V)) == [release(C), release(CTRL)], "and is let go when the other one joins"
    assert combo(release(V), release(C), release(CTRL)) == []
with daemon(mouse.device.path, extra.device.path, BUTTONS="KEY_LEFTCTRL+KEY_C@1209:7a5e"):
    mouse_copy, extra_copy = copy_of(mouse), copy_of(extra)
    assert combo(press(CTRL), press(C)) == []
    time.sleep(0.25)
    assert on(mouse, mouse_copy, move(-50), move(-100)) == [move(-50), *tap(UP)]
    assert combo(release(C), release(CTRL)) == [], "a combo as the single button"
    assert combo(press(CTRL), press(C), release(C), release(CTRL)) == [press(CTRL), *tap(C), release(CTRL)]
    assert combo(press(CTRL)) == []
    time.sleep(0.25)
    assert combo() == [press(CTRL)] and combo(release(CTRL)) == [release(CTRL)], "half of it does not wait forever"
mouse.close(), extra.close()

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
    fake = plug()
    clone = copy_of(fake)
    other = threading.Timer(0.1, plug, ("sidevol test other", 0x7A60, KEYBOARD))
    other.start()
    slowest = 0
    for _ in range(100):  # half a second, with another device plugged in meanwhile
        start = time.monotonic()
        send(move(1))
        select.select([clone], [], [], 1)
        slowest = max(slowest, time.monotonic() - start)
        time.sleep(0.005)
        while clone.read_one():
            pass
    assert slowest < 0.08, f"the pointer stopped for {slowest:.3f} s"
    other.join()
    fake.close()
    time.sleep(0.3)
    assert proc.poll() is None

fake = plug()
send(press(e.BTN_MIDDLE))
with daemon(BUTTONS="BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5e"):
    time.sleep(0.4)
    assert sum(InputDevice(p).name == NAME for p in list_devices()) == 1, "not taken while a button is down"
    send(release(e.BTN_MIDDLE))
    clone = copy_of(fake)
    fake.close()

# What the service reports to systemd. Only mouse buttons here: a key would make it take the real mice too.
with tempfile.TemporaryDirectory() as tmp, socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM) as systemd:
    systemd.bind(f"{tmp}/notify")
    systemd.settimeout(3)
    status = lambda: systemd.recv(4096).decode().removeprefix("STATUS=")
    with daemon(BUTTONS="BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5f", NOTIFY_SOCKET=f"{tmp}/notify"):
        assert status().startswith("No connected mouse or keyboard has"), "nothing plugged in"
        second, mouse = plug("sidevol test second", 0x7A5F), plug()
        assert status() == "", "all found"
        mouse.close()
        assert status().startswith("No connected mouse or keyboard has"), "unplugged"
        mouse = UInput(MOUSE, name=NAME, vendor=0x1209, product=0x7A5E)
        assert status() == ""
    mouse.device.grab()
    with daemon(BUTTONS="BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5f", NOTIFY_SOCKET=f"{tmp}/notify"):
        assert status().startswith("Another program"), "held by another program"
        mouse.close()
        assert status().startswith("No connected mouse or keyboard has"), "the held one is gone"
    second.close()

def learn(*events, option="--learn"):
    mouse, extra, keyboard = plug(), plug("sidevol test extra", caps=KEYBOARD), plug("sidevol test keyboard", 0x7A5F, KEYBOARD)
    proc = subprocess.Popen(["./sidevold", option, "/dev/null", *(d.device.path for d in (mouse, extra, keyboard))],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    time.sleep(0.4)
    for event in events:
        if isinstance(event, float):
            time.sleep(event)
            continue
        assert proc.poll() is None, "waits until the buttons are let go"
        source, (type_, code, value) = event if len(event) == 2 else (None, event)
        device = {"mouse": extra, "laptop": keyboard}.get(source, mouse)
        device.write(type_, code, value)
        device.syn()
        time.sleep(0.01)
    out, err = proc.communicate(timeout=2)
    for device in (mouse, extra, keyboard):
        device.close()
    return proc.returncode, out.strip(), err.replace("First button: ", "1:").replace("Second button: ", "2:").splitlines()

def hold(*codes, on=None):
    return [*((on, press(c)) for c in codes), 0.35, *((on, release(c)) for c in reversed(codes))]

SAME, PART = "  That is the same button as the first one. Press a different one, or press Esc and run: sidevol single", "  One of the two contains the other, so they cannot be told apart. Press a different one."
SHORT = "  That was too short, hold it for a moment. If you did, this button lets go by itself and cannot be used."
BACK_FWD = "BTN_SIDE@1209:7a5e,BTN_EXTRA@1209:7a5e"
cases = [
    ([*hold(BACK), *hold(BACK), *hold(FWD)], (0, BACK_FWD, ["1:back", "2:", SAME, "2:forward"])),
    ([*hold(CTRL, C, on="mouse"), *hold(CTRL, C, on="mouse"), *hold(CTRL, on="mouse"), *hold(CTRL, V, on="mouse")],
     (0, "KEY_LEFTCTRL+KEY_C@1209:7a5e,KEY_LEFTCTRL+KEY_V@1209:7a5e", ["1:leftctrl + c", "2:", SAME, "2:", PART, "2:leftctrl + v"])),
    ([*hold(CTRL, on="mouse"), move(3), *hold(CTRL, on="laptop")],
     (0, "KEY_LEFTCTRL@1209:7a5e,KEY_LEFTCTRL@1209:7a5f", ["1:leftctrl", "2:leftctrl"])),
    ([press(BACK), 0.35, press(FWD), 0.35, release(BACK), release(FWD)], (0, BACK_FWD, ["1:back", "2:forward"])),
    ([press(BACK), press(FWD), 0.35, release(BACK), release(FWD)], (0, BACK_FWD, ["1:back", "2:forward"])),
    ([("mouse", press(CTRL)), ("mouse", press(C)), 0.35, ("mouse", press(V)), 0.35, *(("mouse", release(c)) for c in (V, C, CTRL))],
     (0, "KEY_LEFTCTRL+KEY_C@1209:7a5e,KEY_V@1209:7a5e", ["1:leftctrl + c", "2:v"])),
    ([*tap(BACK), *hold(BACK), *hold(e.BTN_LEFT), *hold(FWD)],
     (0, BACK_FWD, ["1:", SHORT, "1:back", "2:", "  Left and right click cannot be used.", "2:forward"])),
    ([*hold(BACK), ("laptop", press(e.KEY_ESC))], (1, "", ["1:back", "2:", "Cancelled, the buttons stay as they were."])),
]
with ThreadPoolExecutor() as pool:
    for (_, wanted), result in zip(cases, pool.map(lambda case: learn(*case[0]), cases)):
        assert result == wanted, result
    one = pool.submit(learn, *hold(BACK, FWD), *hold(C, on="mouse"), option="--learn-one")
    assert one.result() == (0, "KEY_C@1209:7a5e", ["Button: ", "  One button at a time, please.", "Button: c"]), one.result()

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
        assert f.read().split("\n")[:-1] == ["set-mute @DEFAULT_AUDIO_SINK@ 0", "set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ 6%+", "set-volume @DEFAULT_AUDIO_SINK@ 3%-"]

for bad in ({"SENSITIVITY": "0"}, {"SENSITIVITY": "fast"}, {"DIRECTION": "up"}, {"VOLUME_STEP": "101"},
            {"BUTTONS": "BTN_LEFT"}, {"BUTTONS": "BTN_SIDE,"}, {"BUTTONS": "BTN_SIDE,BTN_SIDE"}, {"BUTTONS": "BTN_LEFT,BTN_SIDE"}, {"BUTTONS": "BTN_SIDE,x"}, {"BUTTONS": "BTN_SIDE,BTN_EXTRA,"},
            {"BUTTONS": "KEY_A,BTN_SIDE"}, {"BUTTONS": "KEY_A@1209,BTN_SIDE"}, {"BUTTONS": "KEY_ESC@1:1,BTN_SIDE"},
            {"BUTTONS": "KEY_A+KEY_B@1:1,KEY_B@1:1"}, {"BUTTONS": "@1:1,BTN_SIDE"}):
    assert subprocess.run(["./sidevold", "/dev/null"], env=os.environ | bad, stderr=subprocess.DEVNULL).returncode == 2, bad

# The sidevol command, on a copy that writes to a temporary file, with sudo and systemd kept out.
with tempfile.TemporaryDirectory() as tmp:
    conf = f"{tmp}/sidevol.conf"
    with open("sidevol") as f, open("sidevol.conf") as c, open(conf, "w") as out:
        script = f.read().replace("/etc/sidevol.conf", conf)
        out.write(c.read().replace("VOLUME_STEP=0\n", ""))  # a missing line is added
    for name, body in (("id", "echo 0"), ("wpctl", ""), ("systemctl", f'[ "$1" = is-active ] && exec test ! -e {tmp}/stopped; [ "$1" = show ] && exec cat {tmp}/status; echo "$@" >> {tmp}/log'),
                       ("sidevold", f'echo "$1" >> {tmp}/log; cat {tmp}/learned')):
        with open(f"{tmp}/{name}", "w") as f:
            f.write(f"#!/bin/sh\n{body}\n")
        os.chmod(f"{tmp}/{name}", 0o755)

    def cli(*args, script=script):
        return subprocess.run(["sh", "-c", script, f"{tmp}/sidevol", *args], capture_output=True, text=True,
                              env=os.environ | {"PATH": f"{tmp}:{os.environ['PATH']}"})

    for args in (["horizontal"], ["sensitivity", "25"], ["step", "3"]):
        assert cli(*args).returncode == 0, args
    shown = "DIRECTION=horizontal\nSENSITIVITY=25\nBUTTONS=BTN_SIDE,BTN_EXTRA\nVOLUME_STEP=3\n"
    assert cli().stdout.startswith(shown)
    with open(f"{tmp}/status", "w") as f:
        f.write("\n")
    assert cli().stdout.startswith(shown + "\nUsage"), "nothing to say when all is well"
    with open(f"{tmp}/status", "w") as f:
        f.write("No mouse is connected.\n")
    assert cli().stdout.startswith(shown + "\nNo mouse is connected.\n\nUsage"), "shows what the service reports"
    open(f"{tmp}/stopped", "w").close()
    assert "sidevol is not running" in cli().stdout, "says so when the service is down"
    os.remove(f"{tmp}/stopped")
    for args in (["help"], ["he"], ["-h"], ["--help"]):
        assert cli(*args).returncode == 0 and "sensitivity <1-100>" in cli(*args).stdout
    for args in (["up"], ["sensitivity"], ["sensitivity", "0"], ["step", "101"], ["step", "2/x"], ["step", ""], ["vertical", "1"]):
        assert cli(*args).returncode == 2, args
    assert cli().stdout.startswith(shown), "wrong input changes nothing"
    with open(f"{tmp}/log") as f:
        assert f.read() == "restart sidevol\n" * 3, "applied right away"
    without = script.replace("command -v wpctl", "command -v no-such-program")
    assert cli("step", "5", script=without).returncode == 1 and cli().stdout.startswith(shown), "says so when wpctl is missing"
    assert cli("step", "3", script=without).returncode == 1 and cli("step", "0", script=without).returncode == 0
    for args in (["ve"], ["se", "7"], ["st", "0"]):
        assert cli(*args).returncode == 0, args
    assert cli().stdout.startswith("DIRECTION=vertical\nSENSITIVITY=7\nBUTTONS=BTN_SIDE,BTN_EXTRA\nVOLUME_STEP=0\n"), "short forms"
    assert cli("ho").stdout == "DIRECTION=horizontal\n"

    around = "stop sidevol\n--learn\nstart sidevol\n"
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
