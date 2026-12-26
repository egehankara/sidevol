# yanses

Hold both side buttons of your mouse (back + forward) and move the mouse:
forward turns the volume up, backward turns it down. Linux only.

The side buttons keep working normally when pressed one at a time.

## Install

Needs systemd, a C compiler, make, pkg-config and the libevdev and libsystemd headers:

- Debian/Ubuntu: `sudo apt install build-essential pkg-config libevdev-dev libsystemd-dev`
- Fedora: `sudo dnf install gcc make pkgconf libevdev-devel systemd-devel`
- Arch: `sudo pacman -S base-devel libevdev`

Then, in this folder:

    make
    sudo make install

It starts right away and whenever a mouse is plugged in. Remove it with
`sudo make uninstall`; your settings stay in `/etc/yanses.conf`, delete that file too if you want.

## Settings

Changes apply right away and are kept in `/etc/yanses.conf`. It asks for your password.
The first two letters are enough: `yanses ve`, `yanses se 20`.

| Command | What it does | Default |
|---|---|---|
| `yanses` | shows the current settings | |
| `yanses help` | lists the commands | |
| `yanses vertical` | forward = louder, backward = quieter | yes |
| `yanses horizontal` | right = louder, left = quieter | |
| `yanses sensitivity 20` | 1 to 100, higher = less movement needed | `10` |
| `yanses step 2` | percent per step, 1 to 100; `0` = the desktop's own step | `0` |

With a step above 0 the volume is set through `wpctl` (PipeWire/WirePlumber), stops at
100% and shows no popup. On GNOME you can keep the popup: leave it at `0` and change GNOME's own
step, which also applies to the keyboard keys (1 to 20):

    gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2

## Good to know

- By default it sends the normal volume keys, so it works on X11 and Wayland. On window managers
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

Kaldırmak için `sudo make uninstall`. Ayarların `/etc/yanses.conf` dosyasında kalır, istersen onu da sil.

## Ayarlar

Hemen uygulanır ve `/etc/yanses.conf` dosyasında saklanır. Şifreni sorar.
İlk iki harf yeter: `yanses ve`, `yanses se 20`.

| Komut | Ne yapar | Varsayılan |
|---|---|---|
| `yanses` | şu anki ayarları gösterir | |
| `yanses help` | komutları listeler | |
| `yanses vertical` | dikey: ileri = aç, geri = kıs | evet |
| `yanses horizontal` | yatay: sağ = aç, sol = kıs | |
| `yanses sensitivity 20` | 1-100, büyük sayı = daha az hareket yeter | `10` |
| `yanses step 2` | adım başına yüzde, 1-100; `0` = masaüstünün kendi adımı | `0` |

Adım 0'dan büyükse ses `wpctl` ile (PipeWire/WirePlumber) ayarlanır, %100'de durur ve
ses göstergesi çıkmaz. GNOME'da gösterge kalsın istersen `0` bırakıp GNOME'un kendi adımını
değiştir (1-20, klavyedeki ses tuşlarını da etkiler):

    gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
