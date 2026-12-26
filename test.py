"""End-to-end check with a fake mouse. Needs python-evdev and access to /dev/uinput."""
import subprocess, time
from evdev import InputDevice, UInput, ecodes as e, list_devices

NAME = "yanses test mouse"
fake = UInput({e.EV_KEY: [e.BTN_LEFT, e.BTN_RIGHT, e.BTN_MIDDLE, e.BTN_SIDE, e.BTN_EXTRA],
               e.EV_REL: [e.REL_X, e.REL_Y, e.REL_WHEEL]}, name=NAME, vendor=0x1209, product=0x7A5E)
time.sleep(0.5)
proc = subprocess.Popen(["./yanses", fake.device.path])
time.sleep(0.5)
clone = next(d for d in map(InputDevice, list_devices()) if d.name == NAME and d.path != fake.device.path)
clone.grab()  # keep the test events away from the desktop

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
def tap(c): return [press(c), release(c)]
BACK, FWD, UP, DOWN = e.BTN_SIDE, e.BTN_EXTRA, e.KEY_VOLUMEUP, e.KEY_VOLUMEDOWN

try:
    send(move(5), *tap(e.BTN_LEFT))
    assert got() == [move(5), *tap(e.BTN_LEFT)], "normal use passes through"

    send(press(BACK)); assert got() == [], "side button waits"
    send(release(BACK)); assert got() == tap(BACK), "short click still works"

    send(press(FWD)); time.sleep(0.25)
    assert got() == [press(FWD)], "long hold reaches the desktop"
    send(release(FWD)); assert got() == [release(FWD)]

    send(press(BACK), press(FWD), (e.EV_REL, e.REL_X, 9), move(-250))
    assert got() == tap(UP) * 2, "forward = volume up, cursor and buttons stay quiet"
    send(move(250)); assert got() == tap(DOWN) * 2, "backward = volume down"
    send(release(BACK), move(3), release(FWD)); assert got() == [move(3)], "no click after the gesture"

    send(press(BACK)); time.sleep(0.25); send(press(FWD))
    assert got() == tap(BACK), "late second button releases the first"
    send(release(FWD), release(BACK)); assert got() == []

    send(*tap(BACK)); assert got() == tap(BACK), "clicks work again afterwards"
    fake.close()
    assert proc.wait(2) == 0, "unplugging is a clean exit"
    print("ok")
finally:
    proc.kill()
