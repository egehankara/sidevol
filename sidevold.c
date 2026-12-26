// sidevold: hold two mouse buttons and move the mouse to change the volume.
// Usage: sidevold /dev/input/eventN   (settings come from the environment, see sidevol.conf)
//        sidevold --learn /dev/input/event*   prints the two buttons that get pressed
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <libevdev/libevdev-uinput.h>
#include <poll.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <systemd/sd-login.h>
#include <time.h>
#include <unistd.h>

#define HOLD_MS 200 // one button alone is held back this long, waiting for the other one
#define LEARN_MS 15000

static struct libevdev_uinput *out;
static int buttons[2] = {BTN_SIDE, BTN_EXTRA}, held[2], sent[2];
static int gesture, pending = -1, moved, steps;
static int horizontal, distance, percent;
static long deadline;

static long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void key(int code, int value) {
    libevdev_uinput_write_event(out, EV_KEY, code, value);
    libevdev_uinput_write_event(out, EV_SYN, SYN_REPORT, 0);
}

// Runs wpctl as the user at the screen, because the sound server belongs to them.
static void set_volume(int change) {
    pid_t pid = fork();
    if (pid == 0) {
        uid_t uid;
        char amount[16], runtime[40];
        if (sd_seat_get_active("seat0", NULL, &uid) < 0) _exit(1);
        struct passwd *pw = getpwuid(uid);
        if (!pw) _exit(1);
        if (geteuid() == 0 &&
            (initgroups(pw->pw_name, pw->pw_gid) || setgid(pw->pw_gid) || setuid(uid)))
            _exit(1);
        snprintf(runtime, sizeof runtime, "/run/user/%u", uid);
        setenv("XDG_RUNTIME_DIR", runtime, 1);
        snprintf(amount, sizeof amount, "%d%%%c", abs(change), change > 0 ? '+' : '-');
        // The mouse waits for this, so a hung sound server must not block it.
        execlp("timeout", "timeout", "1", "wpctl", "set-volume", "-l", "1.0",
               "@DEFAULT_AUDIO_SINK@", amount, NULL);
        _exit(127);
    }
    if (pid > 0) waitpid(pid, NULL, 0);
}

static void apply_steps(void) {
    if (percent) {
        int change = steps * percent;
        set_volume(change > 100 ? 100 : change < -100 ? -100 : change);
        steps = 0;
    }
    for (; steps; steps -= steps > 0 ? 1 : -1) {
        int code = steps > 0 ? KEY_VOLUMEUP : KEY_VOLUMEDOWN;
        key(code, 1);
        key(code, 0);
    }
}

static void button(int i, int down) {
    int code = buttons[i], other = !i;
    held[i] = down;
    if (down && held[other]) {
        gesture = 1;
        moved = 0;
        pending = -1;
        if (sent[other]) key(buttons[other], 0);
        sent[other] = 0;
    } else if (down) {
        pending = i;
        deadline = now_ms() + HOLD_MS;
    } else if (gesture) {
        gesture = held[other];
    } else {
        if (!sent[i]) key(code, 1);
        key(code, 0);
        sent[i] = 0;
        pending = -1;
    }
}

static void handle(const struct input_event *e) {
    if (e->type == EV_SYN && e->code == SYN_DROPPED) return;
    if (e->type == EV_KEY && e->value == 2) return; // the clone repeats keys by itself
    for (int i = 0; i < 2; i++)
        if (e->type == EV_KEY && e->code == buttons[i]) {
            button(i, e->value);
            return;
        }
    if (held[0] && held[1] && e->type == EV_REL && (e->code == REL_X || e->code == REL_Y)) {
        if (horizontal && e->code == REL_X) moved += e->value;
        if (!horizontal && e->code == REL_Y) moved -= e->value; // negative when moving forward
        steps += moved / distance;
        moved %= distance;
        return;
    }
    libevdev_uinput_write_event(out, e->type, e->code, e->value);
}

static int setting(const char *name, int fallback, int min, int max) {
    const char *text = getenv(name);
    char *end;
    if (!text || !*text) return fallback;
    long value = strtol(text, &end, 10);
    if (*end || value < min || value > max) {
        fprintf(stderr, "%s must be a number from %d to %d\n", name, min, max);
        exit(2);
    }
    return value;
}

// Left and right click are left out: waiting for a second button would make every click late.
static int usable(int code) { return code >= BTN_MIDDLE && code <= BTN_TASK; }

static void read_buttons(void) {
    const char *text = getenv("BUTTONS");
    char a[32], b[32], rest;
    if (!text || !*text) return;
    if (sscanf(text, "%31[^,],%31[^,]%c", a, b, &rest) == 2) {
        buttons[0] = libevdev_event_code_from_name(EV_KEY, a);
        buttons[1] = libevdev_event_code_from_name(EV_KEY, b);
        if (usable(buttons[0]) && usable(buttons[1]) && buttons[0] != buttons[1]) return;
    }
    fprintf(stderr, "BUTTONS must be two mouse buttons, like BTN_SIDE,BTN_EXTRA\n");
    exit(2);
}

static const char *button_name(int code) {
    return code == BTN_SIDE ? "back" : code == BTN_EXTRA ? "forward" : code == BTN_MIDDLE ? "middle"
                                                                                       : libevdev_event_code_get_name(EV_KEY, code);
}

// Waits until two buttons of one mouse are pressed and let go. The mice are grabbed, so nothing else reacts.
static int learn(int count, char **paths) {
    struct pollfd p[64];
    int mice = 0, found[2], n = 0, from = -1, down = 0;
    for (int i = 0; i < count && mice < 64; i++) {
        struct libevdev *dev = NULL;
        int fd = open(paths[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd >= 0 && libevdev_new_from_fd(fd, &dev) == 0 && libevdev_has_event_code(dev, EV_REL, REL_Y) &&
            libevdev_has_event_code(dev, EV_KEY, BTN_LEFT) && libevdev_grab(dev, LIBEVDEV_GRAB) == 0)
            p[mice++] = (struct pollfd){.fd = fd, .events = POLLIN};
        else if (fd >= 0)
            close(fd);
        libevdev_free(dev); // only the descriptor is needed from here on
    }
    if (!mice) return fprintf(stderr, "No mouse found, or another program is holding it.\n"), 1;

    long end = now_ms() + LEARN_MS;
    while (n < 2 || down) {
        long wait = end - now_ms();
        if (wait <= 0 || poll(p, mice, wait) <= 0) return fprintf(stderr, "Nothing pressed, the buttons stay as they were.\n"), 1;
        for (int i = 0; i < mice; i++) {
            struct input_event e;
            if (p[i].revents & (POLLERR | POLLHUP)) p[i].fd = -1; // unplugged
            while (p[i].fd >= 0 && read(p[i].fd, &e, sizeof e) == sizeof e) {
                if (e.type != EV_KEY || e.value == 2) continue;
                if (e.value == 1 && (e.code == BTN_LEFT || e.code == BTN_RIGHT))
                    fprintf(stderr, "Left and right click cannot be used.\n");
                if (!usable(e.code)) continue;
                if (from != i && n < 2) from = i, n = 0, down = 0;
                int known = n > 0 && (e.code == found[0] || (n == 2 && e.code == found[1]));
                if (from != i || (!known && (n == 2 || !e.value))) continue;
                down += e.value ? 1 : -1;
                if (!known) {
                    found[n++] = e.code;
                    fprintf(stderr, "  %d: %s\n", n, button_name(e.code));
                    end = now_ms() + LEARN_MS;
                }
            }
        }
    }
    printf("%s,%s\n", libevdev_event_code_get_name(EV_KEY, found[0]), libevdev_event_code_get_name(EV_KEY, found[1]));
    return 0;
}

int main(int argc, char **argv) {
    struct libevdev *dev;
    if (argc > 2 && !strcmp(argv[1], "--learn")) return learn(argc - 2, argv + 2);
    if (argc != 2) return fprintf(stderr, "usage: %s /dev/input/eventN\n", argv[0]), 2;
    const char *direction = getenv("DIRECTION");
    horizontal = direction && !strcmp(direction, "horizontal");
    if (direction && *direction && !horizontal && strcmp(direction, "vertical"))
        return fprintf(stderr, "DIRECTION must be vertical or horizontal\n"), 2;
    distance = 1000 / setting("SENSITIVITY", 10, 1, 100);
    percent = setting("VOLUME_STEP", 0, 0, 100);
    read_buttons();

    int fd = open(argv[1], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return perror(argv[1]), 1;
    int rc = libevdev_new_from_fd(fd, &dev);
    if (rc < 0) return fprintf(stderr, "%s: %s\n", argv[1], strerror(-rc)), 1;

    if (!libevdev_has_event_code(dev, EV_KEY, buttons[0]) ||
        !libevdev_has_event_code(dev, EV_KEY, buttons[1]) ||
        !libevdev_has_event_code(dev, EV_REL, REL_Y))
        return printf("%s: does not have both buttons, nothing to do\n", libevdev_get_name(dev)), 0;

    // Grabbing now would leave the held button stuck on the desktop; systemd retries.
    for (int b = BTN_LEFT; b <= BTN_TASK; b++)
        if (libevdev_get_event_value(dev, EV_KEY, b))
            return fprintf(stderr, "a mouse button is held, try again\n"), 1;

    libevdev_enable_event_code(dev, EV_KEY, KEY_VOLUMEUP, NULL);
    libevdev_enable_event_code(dev, EV_KEY, KEY_VOLUMEDOWN, NULL);
    rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &out);
    if (rc < 0) return fprintf(stderr, "uinput: %s\n", strerror(-rc)), 1;
    rc = libevdev_grab(dev, LIBEVDEV_GRAB);
    if (rc < 0) return fprintf(stderr, "grab: %s (another remapper running?)\n", strerror(-rc)), 1;

    struct pollfd p = {.fd = fd, .events = POLLIN};
    unsigned flag = LIBEVDEV_READ_FLAG_NORMAL;
    for (;;) {
        struct input_event e;
        rc = libevdev_next_event(dev, flag, &e);
        if (rc == -EAGAIN && flag == LIBEVDEV_READ_FLAG_SYNC) {
            flag = LIBEVDEV_READ_FLAG_NORMAL;
        } else if (rc == -EAGAIN && steps) {
            apply_steps();
        } else if (rc == -EAGAIN) {
            long wait = pending < 0 ? -1 : deadline - now_ms();
            if (pending >= 0 && wait < 0) wait = 0;
            if (poll(&p, 1, wait) == 0) {
                key(buttons[pending], 1);
                sent[pending] = 1;
                pending = -1;
            }
        } else if (rc < 0) {
            return rc == -ENODEV ? 0 : 1; // ENODEV: mouse unplugged
        } else {
            flag = rc == LIBEVDEV_READ_STATUS_SYNC ? LIBEVDEV_READ_FLAG_SYNC : LIBEVDEV_READ_FLAG_NORMAL;
            handle(&e);
        }
    }
}
