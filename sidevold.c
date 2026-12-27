// Copyright (C) 2026 Egehan Kara
// SPDX-License-Identifier: GPL-3.0-or-later
// sidevold: hold two mouse buttons or keys (or just one) and move the mouse to change the volume.
// Usage: sidevold                   watches every mouse and keyboard that is needed
//        sidevold <device>...       only these, ends when they are gone
//        sidevold --learn <device>...      prints the two buttons or keys that get pressed
//        sidevold --learn-one <device>...  the same for a single one
// Settings come from the environment, see sidevol.conf.
#include <errno.h>
#include <fcntl.h>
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
#include <systemd/sd-daemon.h>
#include <systemd/sd-login.h>
#include <time.h>
#include <unistd.h>

#define HOLD_MS 200 // one button alone is held back this long, waiting for the other one
#define START 50 // with a single button, smaller movements and quick clicks still count as a normal press
#define RETRY_MS 50
#define LEARN_MS 30000
#define MAX 32
#define NODES 1024 // Linux makes no more /dev/input/event* than this
#define COMBO 6 // keys that one button may send together, like Ctrl+C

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
    int down, sent;
    Device *from;
} Key;

typedef struct { // what one button sends
    int codes[COMBO], count;
    unsigned vendor, product;
} Combo;

static Device devices[MAX];
static Key keys[2 * COMBO]; // everything the chosen buttons send; the gesture needs all of it down
static int key_count, queue[2 * COMBO], queued; // the queue holds keys back
static int watching, single, gesture, moved, aside, steps, changed;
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
        // The limit is only for louder: it would also pull a volume above 100% straight down to 100%.
        // Louder also unmutes, like the volume keys do.
        if (change > 0)
            execlp("timeout", "timeout", "1", "sh", "-c",
                   "wpctl set-mute @DEFAULT_AUDIO_SINK@ 0; wpctl set-volume -l 1.0 @DEFAULT_AUDIO_SINK@ \"$0\"", amount, NULL);
        else
            execlp("timeout", "timeout", "1", "wpctl", "set-volume", "@DEFAULT_AUDIO_SINK@", amount, NULL);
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

static int keys_down(void) {
    int n = 0;
    for (int i = 0; i < key_count; i++) n += keys[i].down;
    return n;
}

// The other button did not come: let the desktop have this one.
static void send_queue(void) {
    for (int i = 0; i < queued; i++) {
        Key *k = &keys[queue[i]];
        key(k->from, k->code, 1);
        k->sent = 1;
    }
    queued = 0;
}

static void press(Key *k, Device *d, int down) {
    if (down == k->down || (!down && k->from != d)) return; // the same key on a second device
    k->down = down;
    k->from = d;
    if (down && !single && keys_down() == key_count) {
        gesture = 1;
        moved = 0;
        queued = 0;
        for (int i = key_count; i--;) {
            if (keys[i].sent) key(keys[i].from, keys[i].code, 0);
            keys[i].sent = 0;
        }
    } else if (gesture) {
        gesture = keys_down() > 0;
    } else if (down) {
        if (!queued) {
            deadline = now_ms() + HOLD_MS;
            moved = aside = 0;
        }
        queue[queued++] = k - keys;
    } else {
        send_queue();
        key(d, k->code, 0);
        k->sent = 0;
    }
}

static int is_mouse_button(int code) { return code >= BTN_MOUSE && code <= BTN_TASK; }

static int is_mouse(struct libevdev *dev) {
    return libevdev_has_event_code(dev, EV_REL, REL_X) && libevdev_has_event_code(dev, EV_REL, REL_Y) &&
           libevdev_has_event_code(dev, EV_KEY, BTN_LEFT);
}

static int has_id(struct libevdev *dev, const Key *k) {
    return (unsigned)libevdev_get_id_vendor(dev) == k->vendor && (unsigned)libevdev_get_id_product(dev) == k->product;
}

static void handle(Device *d, const struct input_event *e) {
    if (e->type == EV_SYN && e->code == SYN_DROPPED) return;
    if (e->type == EV_KEY) {
        if (e->value == 2) return; // the copy repeats keys by itself
        for (int i = 0; i < key_count; i++)
            if (e->code == keys[i].code && (!(keys[i].vendor || keys[i].product) || has_id(d->dev, &keys[i]))) {
                press(&keys[i], d, e->value);
                return;
            }
        if (e->value) send_queue(); // keeps fast typing in order
    }
    // A single button waits, however long it is held, until it moves the volume, is let go or gets combined with something.
    int waiting = single && queued == key_count;
    if (waiting && e->type == EV_REL && e->code != REL_X && e->code != REL_Y) send_queue(); // like Ctrl + wheel
    if (waiting && now_ms() < deadline) waiting = 0; // the mouse may move during a quick click
    if ((waiting || (gesture && keys_down() == key_count)) && e->type == EV_REL && (e->code == REL_X || e->code == REL_Y)) {
        if (e->code != (horizontal ? REL_X : REL_Y)) aside += e->value;
        else moved += horizontal ? e->value : -e->value; // negative when moving forward
        if (waiting) {
            if (abs(moved) >= START) {
                gesture = 1;
                moved = queued = 0;
            } else if (abs(aside) >= START) { // going the other way, a little drift is not volume
                moved = aside = 0;
            }
            libevdev_uinput_write_event(d->out, e->type, e->code, e->value);
            return;
        }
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
    for (int i = 0; i < key_count; i++) {
        int any = !(keys[i].vendor || keys[i].product);
        if (libevdev_has_event_code(dev, EV_KEY, keys[i].code) && (any ? usual && is_mouse(dev) : has_id(dev, &keys[i])))
            return 1;
        if (usual && is_mouse(dev) && !is_mouse_button(keys[i].code)) return 1; // any mouse may do the moving
    }
    return 0;
}

static int anything_held(int fd) {
    unsigned char bits[KEY_MAX / 8 + 1] = {0};
    ioctl(fd, EVIOCGKEY(sizeof bits), bits);
    for (unsigned i = 0; i < sizeof bits; i++)
        if (bits[i]) return 1;
    return 0;
}

// Tells systemd what is missing, if anything. The sidevol command shows it.
static void report(int busy) {
    static const char *last;
    int mouse = 0, found = 0;
    for (int i = 0; i < MAX; i++) mouse |= devices[i].fd >= 0 && is_mouse(devices[i].dev);
    for (int k = 0; k < key_count; k++)
        for (int i = 0; i < MAX; i++)
            if (devices[i].fd >= 0 && libevdev_has_event_code(devices[i].dev, EV_KEY, keys[k].code) &&
                (!(keys[k].vendor || keys[k].product) || has_id(devices[i].dev, &keys[k]))) {
                found++;
                break;
            }
    const char *now = mouse && found == key_count ? ""
        : busy ? "Another program, such as keyd or input-remapper, is holding the mouse or keyboard. Close it, then run: sudo systemctl restart sidevol"
        : found < key_count ? "No connected mouse or keyboard has the chosen buttons. To choose others: sidevol keybinds"
        : "No mouse is connected.";
    if (now != last) sd_notifyf(0, "STATUS=%s", last = now);
}

// Takes over a device if it is needed. Returns 1 when that has to wait: a key held now would get stuck on the desktop.
// Returns 2 when another program holds it.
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
        if (rc == -EBUSY) wait = 2;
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
    int kept = 0;
    for (int i = 0; i < queued; i++)
        if (keys[queue[i]].from != d) queue[kept++] = queue[i];
    queued = kept;
    for (int i = 0; i < key_count; i++)
        if (keys[i].from == d) keys[i].down = keys[i].sent = 0;
    gesture = gesture && keys_down();
    if (mover == d) steps = 0;
    libevdev_uinput_destroy(d->out);
    libevdev_free(d->dev);
    close(d->fd);
    d->fd = -1;
    changed = 1;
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
    // IN_ATTRIB: without root, a new device can only be opened once udev has set its permissions.
    // Only new devices are looked at. Opening them all takes long enough to see the pointer stop.
    static char look[NODES]; // 1: look at it, 2: another program holds it
    int notify = -1, scan = 1;
    if (watching || count > NODES) count = NODES;
    memset(look, 1, sizeof look);
    if (watching && ((notify = inotify_init1(IN_NONBLOCK | IN_CLOEXEC)) < 0 || inotify_add_watch(notify, "/dev/input", IN_CREATE | IN_ATTRIB | IN_DELETE) < 0))
        return perror("/dev/input"), 1;
    for (;;) {
        if (scan) {
            scan = 0;
            changed = 1;
            for (int i = 0; i < count; i++) {
                char path[32];
                snprintf(path, sizeof path, "/dev/input/event%d", i);
                if (look[i] == 1) scan |= (look[i] = take(watching ? path : paths[i])) == 1;
            }
        }
        if (changed) report(memchr(look, 2, sizeof look) != NULL);
        changed = 0;
        if (steps) apply_steps();
        long wait = scan ? RETRY_MS : -1;
        if (queued && !(single && queued == key_count)) {
            long left = deadline - now_ms();
            if (left <= 0) send_queue();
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
            _Alignas(struct inotify_event) char events[4096];
            ssize_t length;
            while ((length = read(notify, events, sizeof events)) > 0)
                for (char *at = events; at < events + length;) {
                    struct inotify_event *new = (struct inotify_event *)at;
                    int i;
                    if (new->len && sscanf(new->name, "event%d", &i) == 1 && i >= 0 && i < NODES) look[i] = scan = 1;
                    at += sizeof *new + new->len;
                }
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

// Pressing b would press all of a too, so the two could not be told apart.
static int is_part_of(const Combo *a, const Combo *b) {
    int any = !(a->vendor || a->product) || !(b->vendor || b->product);
    if (!any && (a->vendor != b->vendor || a->product != b->product)) return 0;
    for (int i = 0, k; i < a->count; i++) {
        for (k = 0; k < b->count && b->codes[k] != a->codes[i]; k++);
        if (k == b->count) return 0;
    }
    return 1;
}

// KEY_LEFTCTRL+KEY_C@372e:1019, or just BTN_SIDE
static int read_combo(char *text, Combo *c) {
    char *id = strchr(text, '@'), rest;
    *c = (Combo){0};
    if (id) {
        *id = 0;
        if (sscanf(id + 1, "%4x:%4x%c", &c->vendor, &c->product, &rest) != 2) return 0;
    }
    for (char *name = strtok(text, "+"); name; name = strtok(NULL, "+")) {
        int code = libevdev_event_code_from_name(EV_KEY, name);
        if (c->count == COMBO || !is_usable(code) || (!id && !is_mouse_button(code))) return 0;
        c->codes[c->count++] = code;
    }
    return c->count > 0;
}

static void read_buttons(void) {
    const char *wanted = getenv("BUTTONS");
    char text[512];
    Combo c[2];
    int length = snprintf(text, sizeof text, "%s", wanted && *wanted ? wanted : "BTN_SIDE,BTN_EXTRA");
    char *second = strchr(text, ',');
    if (second) *second++ = 0;
    single = !second;
    if (length >= (int)sizeof text || !read_combo(text, &c[0]) ||
        (second && (!read_combo(second, &c[1]) || is_part_of(&c[0], &c[1]) || is_part_of(&c[1], &c[0])))) {
        fprintf(stderr, "BUTTONS is not right, run: sidevol keybinds\n");
        exit(2);
    }
    for (int b = 0; b < (single ? 1 : 2); b++)
        for (int i = 0, k; i < c[b].count; i++) {
            Key new = {.code = c[b].codes[i], .vendor = c[b].vendor, .product = c[b].product};
            // Ctrl+C and Ctrl+V on one mouse share their Ctrl
            for (k = 0; k < key_count && (keys[k].code != new.code || keys[k].vendor != new.vendor || keys[k].product != new.product); k++);
            if (k == key_count) keys[key_count++] = new;
        }
}

static void print_combo(const Combo *c) {
    for (int i = 0; i < c->count; i++) {
        int code = c->codes[i];
        const char *name = code == BTN_SIDE ? "back" : code == BTN_EXTRA ? "forward" : libevdev_event_code_get_name(EV_KEY, code) + 4;
        if (i) fprintf(stderr, " + ");
        for (; *name; name++) fputc(*name >= 'A' && *name <= 'Z' ? *name + 'a' - 'A' : *name, stderr); // not tolower: Turkish i
    }
    fprintf(stderr, "\n");
}

// Waits for a key to go down or up. Returns the device's place in the list, or -1 when time is up.
static int next_key(struct pollfd *p, int n, long end, struct input_event *e) {
    for (;;) {
        for (int i = 0; i < n; i++)
            while (p[i].fd >= 0 && read(p[i].fd, e, sizeof *e) == sizeof *e)
                if (e->type == EV_KEY && e->value != 2) return i;
        long wait = end - now_ms();
        if (wait <= 0 || poll(p, n, wait) <= 0) return -1;
        for (int i = 0; i < n; i++)
            if (p[i].revents & (POLLERR | POLLHUP)) p[i].fd = -1; // unplugged
    }
}

// Takes every mouse and keyboard, up to 64. Returns how many.
static int grab_inputs(int count, char **paths, struct pollfd *p, struct libevdev **devs, const char **nodes) {
    int n = 0;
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
    return n;
}

// Asks for one or two buttons, one after the other. The devices are grabbed, so nothing else reacts.
static int learn(int wanted, int count, char **paths) {
    struct pollfd p[64];
    struct libevdev *devs[64];
    const char *nodes[64];
    Combo chosen[2];
    struct { int device, code, attempt; } down[64];
    int downs = 0, attempt = 0, again = 0, i = 0;
    struct input_event e;
    int n = grab_inputs(count, paths, p, devs, nodes);
    if (!n) return fprintf(stderr, "No mouse or keyboard found, or another program is holding them.\n"), 1;

    for (int k = 0; k < wanted;) {
        Combo *c = &chosen[k];
        const char *problem = NULL;
        int mine = 0, mouse_buttons = 0, tied = 0;
        long end = now_ms() + LEARN_MS, settled = 0;
        *c = (Combo){0};
        attempt++; // keys still down from an earlier attempt do not count in this one
        fprintf(stderr, k ? "Second button: " : wanted == 2 ? "First button: " : "Button: ");
        // A button may send several keys. They count as one once nothing changes for a moment.
        for (;;) {
            int waiting = c->count && !problem;
            if (!again) i = next_key(p, n, waiting ? settled : end, &e);
            again = 0;
            if (i < 0 && waiting) break;
            if (i < 0) return fprintf(stderr, "\nNothing pressed, the buttons stay as they were.\n"), 1;
            if (e.value && e.code == KEY_ESC) return fprintf(stderr, "\nCancelled, the buttons stay as they were.\n"), 1;
            if (!e.value) {
                int d = 0;
                while (d < downs && (down[d].device != i || down[d].code != e.code)) d++;
                if (d == downs) continue;
                int was_mine = down[d].attempt == attempt;
                down[d] = down[--downs];
                if (!was_mine) continue;
                mine--;
                if (!problem) problem = "That was too short, hold it for a moment. If you did, this button lets go by itself and cannot be used.";
                if (!mine) break;
                continue;
            }
            int mouse_button = is_mouse_button(e.code), left_or_right = e.code == BTN_LEFT || e.code == BTN_RIGHT;
            if (k + 1 < wanted && waiting && mouse_button && mouse_buttons && !left_or_right) { // both pressed at once
                again = 1;
                break;
            }
            if (downs == 64) continue;
            down[downs].device = i;
            down[downs].code = e.code;
            down[downs++].attempt = attempt;
            mine++;
            if (problem) continue;
            unsigned vendor = libevdev_get_id_vendor(devs[i]), product = libevdev_get_id_product(devs[i]);
            if (left_or_right) {
                problem = "Left and right click cannot be used.";
            } else if (!is_usable(e.code) || !(vendor || product || mouse_button)) {
                problem = "That one cannot be used.";
            } else if (c->count == COMBO || (mouse_button && mouse_buttons) || (c->count && (c->vendor != vendor || c->product != product))) {
                problem = "One button at a time, please.";
            } else {
                c->codes[c->count++] = e.code;
                c->vendor = vendor;
                c->product = product;
                mouse_buttons += mouse_button;
                tied |= !mouse_button || is_virtual(nodes[i]);
                settled = now_ms() + HOLD_MS;
            }
        }
        // A mouse button works on every mouse. A key is tied to its device, so the others are left alone.
        if (!tied) c->vendor = c->product = 0;
        if (!problem && k && is_part_of(&chosen[0], c) && is_part_of(c, &chosen[0]))
            problem = "That is the same button as the first one. Press a different one, or press Esc and run: sidevol single";
        if (!problem && k && (is_part_of(&chosen[0], c) || is_part_of(c, &chosen[0])))
            problem = "One of the two contains the other, so they cannot be told apart. Press a different one.";
        if (problem) {
            fprintf(stderr, "\n  %s\n", problem);
        } else {
            print_combo(c);
            k++;
        }
    }
    // Let go of everything first, or the desktop would see the end of it.
    for (long end = now_ms() + LEARN_MS; downs && (i = next_key(p, n, end, &e)) >= 0;)
        for (int d = 0; !e.value && d < downs; d++)
            if (down[d].device == i && down[d].code == e.code) down[d--] = down[--downs];
    for (int k = 0; k < wanted; k++) {
        for (int c = 0; c < chosen[k].count; c++) printf("%s%s", c ? "+" : k ? "," : "", libevdev_event_code_get_name(EV_KEY, chosen[k].codes[c]));
        if (chosen[k].vendor || chosen[k].product) printf("@%04x:%04x", chosen[k].vendor, chosen[k].product);
    }
    printf("\n");
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 2 && !strcmp(argv[1], "--learn")) return learn(2, argc - 2, argv + 2);
    if (argc > 2 && !strcmp(argv[1], "--learn-one")) return learn(1, argc - 2, argv + 2);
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
