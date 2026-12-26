// sidevold: hold both mouse side buttons and move the mouse to change the volume.
// Usage: sidevold /dev/input/eventN   (settings come from the environment, see sidevol.conf)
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

#define HOLD_MS 200 // a lone side button is held back this long, waiting for the other one

static struct libevdev_uinput *out;
static int held[2], sent[2]; // [0] = back, [1] = forward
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

static void side_button(int i, int down) {
    int code = BTN_SIDE + i, other = !i;
    held[i] = down;
    if (down && held[other]) {
        gesture = 1;
        moved = 0;
        pending = -1;
        if (sent[other]) key(BTN_SIDE + other, 0);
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
    if (e->type == EV_KEY && (e->code == BTN_SIDE || e->code == BTN_EXTRA)) {
        side_button(e->code - BTN_SIDE, e->value);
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

int main(int argc, char **argv) {
    struct libevdev *dev;
    if (argc != 2) return fprintf(stderr, "usage: %s /dev/input/eventN\n", argv[0]), 2;
    const char *direction = getenv("DIRECTION");
    horizontal = direction && !strcmp(direction, "horizontal");
    if (direction && *direction && !horizontal && strcmp(direction, "vertical"))
        return fprintf(stderr, "DIRECTION must be vertical or horizontal\n"), 2;
    distance = 1000 / setting("SENSITIVITY", 10, 1, 100);
    percent = setting("VOLUME_STEP", 0, 0, 100);

    int fd = open(argv[1], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return perror(argv[1]), 1;
    int rc = libevdev_new_from_fd(fd, &dev);
    if (rc < 0) return fprintf(stderr, "%s: %s\n", argv[1], strerror(-rc)), 1;

    if (!libevdev_has_event_code(dev, EV_KEY, BTN_SIDE) ||
        !libevdev_has_event_code(dev, EV_KEY, BTN_EXTRA) ||
        !libevdev_has_event_code(dev, EV_REL, REL_Y))
        return printf("%s: no side buttons, nothing to do\n", libevdev_get_name(dev)), 0;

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
                key(BTN_SIDE + pending, 1);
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
