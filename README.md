# yanses

Hold both side buttons of your mouse (back + forward) and move the mouse:
forward turns the volume up, backward turns it down. Linux only.

The side buttons keep working normally when pressed one at a time.

## Install

Needs systemd, a C compiler, make, pkg-config and libevdev headers:

- Debian/Ubuntu: `sudo apt install build-essential pkg-config libevdev-dev`
- Fedora: `sudo dnf install gcc make pkgconf libevdev-devel`
- Arch: `sudo pacman -S base-devel libevdev`

Then, in this folder:

    make
    sudo make install

It starts right away and whenever a mouse is plugged in. Remove it with `sudo make uninstall`.

## Sensitivity

Default: one volume step per 100 mouse counts. For finer or faster control, create
`/etc/yanses.conf` with for example `STEP=60` (smaller = faster), then run
`sudo systemctl restart 'yanses@*'`.

## Good to know

- It sends the normal volume keys, so it works on X11 and Wayland. On window managers
  without a desktop (Sway, i3...) the volume keys must be bound to something.
- A side button held alone reaches programs after 0.2 seconds, a short click when released.
- It takes over the mouse, so it cannot share it with input-remapper, keyd and similar tools.

---

# Türkçe

Farenin iki yan tuşuna (geri + ileri) birlikte bas ve fareyi oynat: ileri itince ses
açılır, geri çekince kısılır. Sadece Linux. Tuşlar tek tek basılınca eskisi gibi çalışır.

Yukarıdaki paketleri kur, sonra bu klasörde:

    make
    sudo make install

Kaldırmak için `sudo make uninstall`. Hız ayarı için `/etc/yanses.conf` dosyasına `STEP=60`
gibi bir değer yaz (küçük = hızlı), sonra `sudo systemctl restart 'yanses@*'`.
