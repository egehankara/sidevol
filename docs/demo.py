"""Draws docs/demo-dark.webp and docs/demo-light.webp, in GitHub's colours on a transparent background.
Needs pycairo and Pillow. Run: python3 docs/demo.py
For a look at single frames: python3 docs/demo.py sheet.png 0.3 1.6 7.6"""
import math, multiprocessing, sys
from pathlib import Path
import cairo
from PIL import Image

W, H, SS, STEP_MS = 540, 322, 2, 30  # drawn at twice the size, sharp on high-density screens
THEMES = {
    "dark": dict(text="#f0f6fc", dim="#9198a1", line="#3d444d", panel="#151b23", accent="#4493f8", back="#0d1117"),
    "light": dict(text="#1f2328", dim="#59636e", line="#d1d9e0", panel="#f6f8fa", accent="#0969da", back="#ffffff"),
}
KEYS = {  # seconds -> value, eased in between; forward and right are +1
    "press": [(0.6, 0), (0.8, 1), (4.5, 1), (4.7, 0), (5.6, 0), (5.8, 1), (9.5, 1), (9.7, 0)],
    "y": [(1.1, 0), (1.9, 1), (2.1, 1), (3.4, -1), (3.6, -1), (4.3, 0)],
    "x": [(6.1, 0), (6.9, 1), (7.1, 1), (8.4, -1), (8.6, -1), (9.3, 0)],
}
SIDEWAYS, END = (5.1, 10.1), 10.2
WAIST = [(-57, -40), (-57, -14), (-50, 0), (-52, 26)]  # left edge of the mouse, where the side buttons sit


def value(name, t):
    keys = KEYS[name]
    if t <= keys[0][0]:
        return keys[0][1]
    for (t0, a), (t1, b) in zip(keys, keys[1:]):
        if t <= t1:
            u = (t - t0) / (t1 - t0)
            return a + (b - a) * u * u * (3 - 2 * u)
    return keys[-1][1]


def color(c, hexa, alpha=1.0):
    c.set_source_rgba(*(int(hexa[i:i + 2], 16) / 255 for i in (1, 3, 5)), alpha)


def waist(t):
    weights = ((1 - t) ** 3, 3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3)
    return tuple(sum(w * p[k] for w, p in zip(weights, WAIST)) for k in (0, 1))


def side_button(c, top, bottom, push, width):
    points = [p for p in (waist(i / 200) for i in range(201)) if top <= p[1] <= bottom]
    c.move_to(points[0][0] - 6.5 + push, points[0][1])
    for x, y in points[1:]:
        c.line_to(x - 6.5 + push, y)
    c.set_line_width(width)
    c.stroke()


def body(c):
    c.move_to(0, -104)
    c.curve_to(40, -104, 57, -78, 57, -40)
    c.curve_to(57, -14, 50, 0, 52, 26)
    c.curve_to(56, 72, 38, 104, 0, 104)
    c.curve_to(-38, 104, -56, 72, *WAIST[3])
    c.curve_to(*WAIST[2], *WAIST[1], *WAIST[0])
    c.curve_to(-57, -78, -40, -104, 0, -104)
    c.close_path()


def mouse(c, th, press):
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.push_group()
    for top, bottom in ((-31, -20), (0, 11)):
        color(c, th["accent"], 0.28 * press)
        side_button(c, top, bottom, 1.5 * press, 21)
        color(c, th["dim"])
        side_button(c, top, bottom, 1.5 * press, 13)
        color(c, th["accent"], press)
        side_button(c, top, bottom, 1.5 * press, 13)
    body(c)  # a see-through gap between the buttons and the mouse
    c.set_operator(cairo.OPERATOR_CLEAR)
    c.set_line_width(10)
    c.fill_preserve()
    c.stroke()
    c.set_operator(cairo.OPERATOR_OVER)
    c.pop_group_to_source()
    c.paint()
    body(c)
    color(c, th["panel"])
    c.fill()
    c.save()
    body(c)
    c.clip()
    color(c, th["line"])
    c.set_line_width(3)
    c.move_to(0, -104); c.line_to(0, -22)
    c.move_to(-60, -14); c.curve_to(-30, -24, 30, -24, 60, -14)
    c.stroke()
    c.restore()
    body(c)
    color(c, th["text"])
    c.set_line_width(4.5)
    c.stroke()
    for width, col in ((17, th["panel"]), (9, th["dim"])):
        c.move_to(0, -74); c.line_to(0, -54)
        color(c, col)
        c.set_line_width(width)
        c.stroke()


def rounded(c, x, y, w, h, r):
    c.new_sub_path()
    for cx, cy, a in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        c.arc(cx, cy, r, math.radians(a), math.radians(a + 90))
    c.close_path()


def box(c, th, x, y, w, h, r):
    rounded(c, x, y, w, h, r)
    color(c, th["panel"])
    c.fill_preserve()
    color(c, th["line"])
    c.set_line_width(1.5)
    c.stroke()


def text(c, s, x, y, size, col, font="Adwaita Sans", bold=False, center=False):
    c.select_font_face(font, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    c.set_font_size(size)
    color(c, col)
    c.move_to(x - c.text_extents(s).x_advance / 2 if center else x, y)
    c.show_text(s)


def key(c, th, name, x, y, w, press):
    box(c, th, x, y, w, 32, 8)
    rounded(c, x, y, w, 32, 8)
    color(c, th["accent"], press)
    c.fill()
    text(c, name, x + w / 2, y + 21.5, 16, "#ffffff" if press > 0.5 else th["dim"], bold=True, center=True)


def arrow(c, x, y, angle):
    c.save()
    c.translate(x, y)
    c.rotate(math.radians(angle))
    c.set_line_width(2.8)
    c.move_to(0, 7); c.line_to(0, -7)
    c.move_to(-5.5, -1.5); c.line_to(0, -7); c.line_to(5.5, -1.5)
    c.stroke()
    c.restore()


def volume_bar(c, th, x, y, volume):
    box(c, th, x, y, 292, 46, 23)
    y += 23
    color(c, th["text"])
    c.set_line_width(2)
    c.move_to(x + 20, y - 4); c.line_to(x + 25, y - 4); c.line_to(x + 31, y - 9)
    c.line_to(x + 31, y + 9); c.line_to(x + 25, y + 4); c.line_to(x + 20, y + 4)
    c.close_path()
    c.fill_preserve()
    c.stroke()
    for i, r in enumerate((6, 11)):
        color(c, th["text"], 1.0 if volume > (5, 50)[i] else 0.25)
        c.arc(x + 32, y, r, -0.8, 0.8)
        c.stroke()
    for col, w in ((th["line"], 164), (th["accent"], 1.64 * volume)):
        rounded(c, x + 58, y - 3.5, w, 7, 3.5)
        color(c, col)
        c.fill()
    text(c, f"{volume}%", x + 254, y + 6, 16, th["text"], center=True)


def frame(t, th):
    img = cairo.ImageSurface(cairo.FORMAT_ARGB32, W * SS, H * SS)
    c = cairo.Context(img)
    c.scale(SS, SS)
    press, dx, dy = value("press", t), value("x", t), value("y", t)
    sideways = SIDEWAYS[0] <= t < SIDEWAYS[1]
    axis = "x" if sideways else "y"
    speed = value(axis, t + 0.02) - value(axis, t - 0.02)

    c.save()
    c.translate(145 + 26 * dx, 193 - 24 * dy)
    c.scale(0.95, 0.95)
    mouse(c, th, press)
    c.restore()

    volume_bar(c, th, (W - 292) / 2, 4, round((50 + 40 * (dx + dy)) / 5) * 5)
    x = 275
    command = "sidevol horizontal" if sideways else "sidevol vertical"
    c.select_font_face("Adwaita Mono")
    c.set_font_size(16)
    box(c, th, x, 137, c.text_extents(command).x_advance + 24, 32, 8)
    text(c, command, x + 12, 158.5, 16, th["text"], "Adwaita Mono")
    key(c, th, "Back", x, 183, 62, press)
    text(c, "+", x + 75, 205, 17, th["dim"], center=True)
    key(c, th, "Forward", x + 88, 183, 86, press)
    for i, word in enumerate(("louder", "quieter")):
        on = speed * (1, -1)[i] > 0.004
        color(c, th["accent"] if on else th["dim"])
        arrow(c, x + 9 + i * 104, 240, (90, -90)[i] if sideways else (0, 180)[i])
        text(c, word, x + 26 + i * 104, 245.5, 17, th["accent"] if on else th["dim"], bold=on)
    img.flush()
    return Image.frombuffer("RGBa", (W * SS, H * SS), bytes(img.get_data()), "raw", "BGRa", 0, 1).convert("RGBA")


def save(name):
    frames = [frame(i * STEP_MS / 1000, THEMES[name]) for i in range(int(END * 1000 / STEP_MS))]
    frames[0].save(Path(__file__).with_name(f"demo-{name}.webp"), save_all=True, append_images=frames[1:],
                   duration=STEP_MS, loop=0, lossless=True, quality=40, method=3)


if len(sys.argv) > 2:
    sheet = Image.new("RGB", (W * SS * 2, H * SS * len(sys.argv[2:])))
    for row, t in enumerate(sys.argv[2:]):
        for col, th in enumerate(THEMES.values()):
            f = frame(float(t), th)
            sheet.paste(th["back"], (col * f.width, row * f.height, (col + 1) * f.width, (row + 1) * f.height))
            sheet.paste(f, (col * f.width, row * f.height), f)
    sheet.resize((W * 2, H * len(sys.argv[2:]))).save(sys.argv[1])
else:
    with multiprocessing.get_context("fork").Pool(2) as pool:
        pool.map(save, THEMES)
