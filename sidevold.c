// sidevold: hold two mouse buttons or keys and move the mouse to change the volume.
// Usage: sidevold                   watches every mouse and keyboard that is needed
//        sidevold <device>...       only these, ends when they are gone
//        sidevold --learn <device>...   prints the two buttons or keys that get pressed
// Settings come from the environment, see sidevol.conf.
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <grp.h>
#include <libevdev/libevdev-uinput.h>
#include <limits.h>
#include <poll.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <systemd/sd-login.h>
#include <time.h>
#include <unistd.h>

#define HOLD_MS 200 // one button alone is held back this long, waiting for the other one
#define RETRY_MS 50
#define LEARN_MS 15000
#define MAX 32

typedef struct {
    int fd; // -1: free
    unsigned flag;
    struct libevdev *dev;
    struct libevdev_uinput *out; // the copy the desktop sees
    char path[64];
} Device;

typedef struct {
    int code;
    unsigned vendor, product; // 0: on any mouse
    int held, sent;
    Device *from;
} Button;

static Device devices[MAX];
static Button buttons[2] = {{.code = BTN_SIDE}, {.code = BTN_EXTRA}};
static int watching, gesture, pending = -1, moved, steps;
static int horizontal, distance, percent;
static Device *mover;
static long deadline;

static long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void key(Device *d, int code, int value) {
    libevdev_uinput_write_event(d->out, EV_KEY, code, value);
    libevdev_uinput_write_event(d->out, EV_SYN, SYN_REPORT, 0);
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
        key(mover, code, 1);
        key(mover, code, 0);
    }
}

// The other button did not come: let the desktop have this one.
static void send_pending(void) {
    if (pending < 0) return;
    key(buttons[pending].from, buttons[pending].code, 1);
    buttons[pending].sent = 1;
    pending = -1;
}

static void press(int i, Device *d, int down) {
    Button *b = &buttons[i], *other = &buttons[!i];
    if (down == b->held || (!down && b->from != d)) return; // the same button on a second device
    b->held = down;
    b->from = d;
    if (down && other->held) {
        gesture = 1;
        moved = 0;
        pending = -1;
        if (other->sent) key(other->from, other->code, 0);
        other->sent = 0;
    } else if (down) {
        pending = i;
        deadline = now_ms() + HOLD_MS;
    } else if (gesture) {
        gesture = other->held;
    } else {
        send_pending();
        key(d, b->code, 0);
        b->sent = 0;
    }
}

static int is_mouse_button(int code) { return code >= BTN_MOUSE && code <= BTN_TASK; }

static int is_mouse(struct libevdev *dev) {
    return libevdev_has_event_code(dev, EV_REL, REL_X) && libevdev_has_event_code(dev, EV_REL, REL_Y) &&
           libevdev_has_event_code(dev, EV_KEY, BTN_LEFT);
}

static int has_id(struct libevdev *dev, const Button *b) {
    return (unsigned)libevdev_get_id_vendor(dev) == b->vendor && (unsigned)libevdev_get_id_product(dev) == b->product;
}

static void handle(Device *d, const struct input_event *e) {
    if (e->type == EV_SYN && e->code == SYN_DROPPED) return;
    if (e->type == EV_KEY) {
        if (e->value == 2) return; // the copy repeats keys by itself
        for (int i = 0; i < 2; i++)
            if (e->code == buttons[i].code && (!(buttons[i].vendor || buttons[i].product) || has_id(d->dev, &buttons[i]))) {
                press(i, d, e->value);
                return;
            }
        if (e->value) send_pending(); // keeps fast typing in order
    }
    if (buttons[0].held && buttons[1].held && e->type == EV_REL && (e->code == REL_X || e->code == REL_Y)) {
        if (horizontal && e->code == REL_X) moved += e->value;
        if (!horizontal && e->code == REL_Y) moved -= e->value; // negative when moving forward
        steps += moved / distance;
        moved %= distance;
        mover = d;
        return;
    }
    libevdev_uinput_write_event(d->out, e->type, e->code, e->value);
}

static int is_virtual(const char *path) {
    char link[128], real[PATH_MAX];
    snprintf(link, sizeof link, "/sys/class/input/%s", strrchr(path, '/') + 1);
    return realpath(link, real) && strstr(real, "/devices/virtual/input/");
}

// Programs like keyd make their own virtual devices. Those are only used when a button was chosen on them.
static int is_needed(struct libevdev *dev, const char *path) {
    int usual = !watching || !is_virtual(path);
    for (int i = 0; i < 2; i++) {
        int any = !(buttons[i].vendor || buttons[i].product);
        if (libevdev_has_event_code(dev, EV_KEY, buttons[i].code) && (any ? usual && is_mouse(dev) : has_id(dev, &buttons[i])))
            return 1;
        if (usual && is_mouse(dev) && !is_mouse_button(buttons[i].code)) return 1; // any mouse may do the moving
    }
    return 0;
}

static int anything_held(int fd) {
    unsigned char keys[KEY_MAX / 8 + 1] = {0};
    ioctl(fd, EVIOCGKEY(sizeof keys), keys);
    for (unsigned i = 0; i < sizeof keys; i++)
        if (keys[i]) return 1;
    return 0;
}

// Takes over a device if it is needed. Returns 1 when that has to wait: a key held now would get stuck on the desktop.
static int take(const char *path) {
    Device *d = NULL;
    for (int i = 0; i < MAX; i++) {
        if (devices[i].fd < 0) {
            if (!d) d = &devices[i];
        } else if (!strcmp(devices[i].path, path) || !strcmp(libevdev_uinput_get_devnode(devices[i].out), path)) {
            return 0;
        }
    }
    if (!d || strlen(path) >= sizeof d->path) return 0;
    int fd = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return 0;
    struct libevdev *dev = NULL;
    int wait = 0, rc = libevdev_new_from_fd(fd, &dev);
    if (rc < 0 || !is_needed(dev, path)) goto no;
    if ((wait = anything_held(fd))) goto no;
    if ((rc = libevdev_grab(dev, LIBEVDEV_GRAB)) < 0) {
        fprintf(stderr, "%s: %s (is another remapper using it?)\n", libevdev_get_name(dev), strerror(-rc));
        goto no;
    }
    libevdev_enable_event_code(dev, EV_KEY, KEY_VOLUMEUP, NULL);
    libevdev_enable_event_code(dev, EV_KEY, KEY_VOLUMEDOWN, NULL);
    struct libevdev_uinput *out;
    rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &out);
    if (rc < 0 || !libevdev_uinput_get_devnode(out)) {
        fprintf(stderr, "uinput: %s\n", rc < 0 ? strerror(-rc) : "no device node");
        exit(1);
    }
    *d = (Device){.fd = fd, .dev = dev, .out = out, .flag = LIBEVDEV_READ_FLAG_NORMAL};
    strcpy(d->path, path);
    printf("using %s (%s)\n", libevdev_get_name(dev), path);
    fflush(stdout);
    return 0;
no:
    libevdev_free(dev);
    close(fd);
    return wait;
}

static void drop(Device *d) {
    for (int i = 0; i < 2; i++)
        if (buttons[i].held && buttons[i].from == d) {
            buttons[i].held = buttons[i].sent = 0;
            if (pending == i) pending = -1;
        }
    gesture = gesture && (buttons[0].held || buttons[1].held);
    if (mover == d) steps = 0;
    libevdev_uinput_destroy(d->out);
    libevdev_free(d->dev);
    close(d->fd);
    d->fd = -1;
}

static void drain(Device *d) {
    struct input_event e;
    for (;;) {
        int rc = libevdev_next_event(d->dev, d->flag, &e);
        if (rc == -EAGAIN && d->flag == LIBEVDEV_READ_FLAG_NORMAL) return;
        if (rc < 0 && rc != -EAGAIN) { // unplugged
            drop(d);
            return;
        }
        d->flag = rc == LIBEVDEV_READ_STATUS_SYNC ? LIBEVDEV_READ_FLAG_SYNC : LIBEVDEV_READ_FLAG_NORMAL;
        if (rc >= 0) handle(d, &e);
    }
}

// The desktop switches the caps lock light on the copy; pass it on to the real keyboard.
static void copy_lights(Device *d) {
    struct input_event e;
    if (read(libevdev_uinput_get_fd(d->out), &e, sizeof e) == sizeof e && (e.type == EV_LED || e.type == EV_SYN))
        if (write(d->fd, &e, sizeof e) < 0) return;
}

static int run(int count, char **paths) {
    int notify = -1, scan = 1;
    if (watching && ((notify = inotify_init1(IN_NONBLOCK | IN_CLOEXEC)) < 0 || inotify_add_watch(notify, "/dev/input", IN_CREATE) < 0))
        return perror("/dev/input"), 1;
    for (;;) {
        if (scan) {
            glob_t g = {0};
            scan = 0;
            if (watching) glob("/dev/input/event*", 0, NULL, &g);
            for (int i = 0; i < (watching ? (int)g.gl_pathc : count); i++) scan |= take(watching ? g.gl_pathv[i] : paths[i]);
            globfree(&g);
        }
        if (steps) apply_steps();
        long wait = scan ? RETRY_MS : -1;
        if (pending >= 0) {
            long left = deadline - now_ms();
            if (left <= 0) send_pending();
            else if (wait < 0 || left < wait) wait = left;
        }
        struct pollfd p[2 * MAX + 1];
        int open_devices = 0;
        for (int i = 0; i < MAX; i++) {
            int fd = devices[i].fd;
            open_devices += fd >= 0;
            p[2 * i] = (struct pollfd){.fd = fd, .events = POLLIN};
            p[2 * i + 1] = (struct pollfd){.fd = fd < 0 ? -1 : libevdev_uinput_get_fd(devices[i].out), .events = POLLIN};
        }
        p[2 * MAX] = (struct pollfd){.fd = notify, .events = POLLIN};
        if (!open_devices && !watching && !scan) return 0;
        if (poll(p, 2 * MAX + 1, wait) <= 0) continue;
        for (int i = 0; i < MAX; i++) {
            if (p[2 * i + 1].revents & POLLIN) copy_lights(&devices[i]);
            if (p[2 * i].revents) drain(&devices[i]);
        }
        if (p[2 * MAX].revents) {
            char events[4096];
            while (read(notify, events, sizeof events) > 0) scan = 1;
        }
    }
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
static int is_usable(int code) {
    return ((code > KEY_ESC && code < BTN_MISC) || (code >= BTN_MIDDLE && code <= BTN_TASK) ||
            (code >= KEY_OK && code < BTN_TRIGGER_HAPPY)) && libevdev_event_code_get_name(EV_KEY, code);
}

static void read_buttons(void) {
    const char *text = getenv("BUTTONS");
    char name[2][40], rest;
    if (!text || !*text) return;
    if (sscanf(text, "%39[^,],%39[^,]%c", name[0], name[1], &rest) == 2) {
        int good = 1;
        for (int i = 0; i < 2; i++) {
            char *id = strchr(name[i], '@');
            buttons[i] = (Button){0};
            if (id) {
                *id = 0;
                good = good && sscanf(id + 1, "%4x:%4x%c", &buttons[i].vendor, &buttons[i].product, &rest) == 2;
            }
            buttons[i].code = libevdev_event_code_from_name(EV_KEY, name[i]);
            good = good && is_usable(buttons[i].code) && (id || is_mouse_button(buttons[i].code));
        }
        if (good && buttons[0].code != buttons[1].code) return;
    }
    fprintf(stderr, "BUTTONS is not right, run: sidevol keybinds\n");
    exit(2);
}

static void print_name(int number, int code) {
    char name[40];
    snprintf(name, sizeof name, "%s", code == BTN_SIDE ? "....back" : code == BTN_EXTRA ? "....forward" : libevdev_event_code_get_name(EV_KEY, code));
    for (char *c = name; *c; c++)
        if (*c >= 'A' && *c <= 'Z') *c += 'a' - 'A';
    fprintf(stderr, "  %d: %s\n", number, name + 4); // without KEY_ or BTN_
}

// Waits until two buttons or keys are pressed and let go. The devices are grabbed, so nothing else reacts.
static int learn(int count, char **paths) {
    struct pollfd p[64];
    struct libevdev *devs[64];
    const char *nodes[64];
    int n = 0, found[2], held[2] = {0}, chosen = 0;
    char result[2][64];
    for (int i = 0; i < count && n < 64; i++) {
        int fd = open(paths[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC), keyboard = 0;
        if (fd < 0) continue;
        if (libevdev_new_from_fd(fd, &devs[n]) < 0) {
            close(fd);
            continue;
        }
        for (int code = KEY_ESC; code < BTN_MISC; code++) keyboard |= libevdev_has_event_code(devs[n], EV_KEY, code);
        // Enter from typing the command may still be down.
        for (int t = 0; t < 100 && anything_held(fd); t++) usleep(20000);
        if ((keyboard || is_mouse(devs[n])) && !anything_held(fd) && libevdev_grab(devs[n], LIBEVDEV_GRAB) == 0) {
            nodes[n] = paths[i];
            p[n++] = (struct pollfd){.fd = fd, .events = POLLIN};
        } else {
            libevdev_free(devs[n]);
            close(fd);
        }
    }
    if (!n) return fprintf(stderr, "No mouse or keyboard found, or another program is holding them.\n"), 1;

    long end = now_ms() + LEARN_MS;
    while (chosen < 2 || held[0] || held[1]) {
        long wait = end - now_ms();
        if (wait <= 0 || poll(p, n, wait) <= 0) return fprintf(stderr, "Nothing pressed, the buttons stay as they were.\n"), 1;
        for (int i = 0; i < n; i++) {
            struct input_event e;
            if (p[i].revents & (POLLERR | POLLHUP)) p[i].fd = -1; // unplugged
            while (p[i].fd >= 0 && read(p[i].fd, &e, sizeof e) == sizeof e) {
                if (e.type != EV_KEY || e.value == 2) continue;
                if (e.value && e.code == KEY_ESC) return fprintf(stderr, "Cancelled, the buttons stay as they were.\n"), 1;
                if (e.value && (e.code == BTN_LEFT || e.code == BTN_RIGHT)) fprintf(stderr, "Left and right click cannot be used.\n");
                int k = 0;
                while (k < chosen && found[k] != e.code) k++;
                if (k < chosen) held[k] = e.value;
                if (k < chosen || k == 2 || !e.value || !is_usable(e.code)) continue;
                const char *name = libevdev_event_code_get_name(EV_KEY, e.code);
                // A mouse button works on every mouse. A key is tied to its keyboard, so the others are left alone.
                if (is_mouse_button(e.code) && !is_virtual(nodes[i]))
                    snprintf(result[k], sizeof result[k], "%s", name);
                else
                    snprintf(result[k], sizeof result[k], "%s@%04x:%04x", name, libevdev_get_id_vendor(devs[i]), libevdev_get_id_product(devs[i]));
                found[k] = e.code;
                held[k] = 1;
                print_name(++chosen, e.code);
                end = now_ms() + LEARN_MS;
            }
        }
    }
    printf("%s,%s\n", result[0], result[1]);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 2 && !strcmp(argv[1], "--learn")) return learn(argc - 2, argv + 2);
    const char *direction = getenv("DIRECTION");
    horizontal = direction && !strcmp(direction, "horizontal");
    if (direction && *direction && !horizontal && strcmp(direction, "vertical"))
        return fprintf(stderr, "DIRECTION must be vertical or horizontal\n"), 2;
    distance = 1000 / setting("SENSITIVITY", 10, 1, 100);
    percent = setting("VOLUME_STEP", 0, 0, 100);
    read_buttons();
    for (int i = 0; i < MAX; i++) devices[i].fd = -1;
    watching = argc == 1;
    return run(argc - 1, argv + 1);
}
