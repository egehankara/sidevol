<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="docs/demo-light.webp">
    <img src="docs/demo-dark.webp" alt="A mouse, first with both side buttons held down, then with only one. Moving it forward turns the volume up, moving it back turns it down." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Your mouse is the volume knob.</b><br>
  Hold both side buttons, or just one if you like, move the mouse, and the volume follows.
</p>

<p align="center">
  <b>English</b> · <a href="docs/readme/README.tr.md">Türkçe</a> · <a href="docs/readme/README.ru.md">Русский</a> · <a href="docs/readme/README.pl.md">Polski</a> · <a href="docs/readme/README.de.md">Deutsch</a> · <a href="docs/readme/README.fr.md">Français</a> · <a href="docs/readme/README.es.md">Español</a> · <a href="docs/readme/README.pt-br.md">Português (Brasil)</a> · <a href="docs/readme/README.ja.md">日本語</a> · <a href="docs/readme/README.ko.md">한국어</a> · <a href="docs/readme/README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Works on Wayland and X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Needs systemd">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="License: GPL-3.0"></a>
</p>

## Install

### Debian, Ubuntu

Download the `.deb` file from the [latest release](https://github.com/egehankara/sidevol/releases/latest), then in the folder you saved it to:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

It is for 64-bit Intel and AMD computers. To remove it, run `sudo apt remove sidevol`, or `sudo apt purge sidevol` to delete your settings too.

### Arch

Build it as a package, then start it:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

To remove it, run `sudo systemctl disable --now sidevol`, then `sudo pacman -Rns sidevol`.

### Other systems, from source

1. Install what it needs to build:

   | System | Command |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Build and install it:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

To remove it, run `sudo make uninstall` in the same folder; it asks whether to delete your settings too.

However you install it, it then starts by itself at every boot. A mouse you plug in later works too. Use only one of these ways, not several.

## Use

**Two buttons (default):** hold both side buttons (back + forward) and move the mouse: forward is louder, back is quieter. The pointer stays where it is. Pressed one at a time, the side buttons work as they always did.

**One button:** run `sidevol single` and hold the button you want until its name appears. From then on, hold it and move the mouse. If you let go without moving, it does its usual job. `sidevol keybinds` brings back two buttons.

**Other buttons:** `sidevol keybinds` asks for two, one after the other, and `sidevol single` for one. Mouse buttons, keyboard keys and mouse buttons that send a combination like Ctrl+C all work. Only left click, right click and Esc cannot be used.

## Settings

Changes apply right away. The first two letters of a command are enough.

| Command | Short | What it does | Default |
|---|---|---|---|
| `sidevol` | | shows the current settings | |
| `sidevol vertical` | `ve` | forward = louder, back = quieter | yes |
| `sidevol horizontal` | `ho` | right = louder, left = quieter | |
| `sidevol sensitivity 20` | `se 20` | 1 to 100, higher = less movement needed | `10` |
| `sidevol step 2` | `st 2` | percent per volume step, 1 to 100; `0` = the desktop's own step | `0` |
| `sidevol keybinds` | `ke` | choose two buttons or keys by pressing them | back + forward |
| `sidevol single` | `si` | use only one button or key, chosen by pressing it | off |
| `sidevol help` | `he` | lists the commands | |

With a step above 0 the volume is set through `wpctl` (PipeWire with WirePlumber), stops at 100% and shows no popup. To keep the popup on GNOME, leave it at `0` and change GNOME's own step, which also applies to the volume keys on your keyboard:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Good to know

- Nothing happens? Run `sidevol`: below the settings it says so if the service is not running, no connected device has the chosen buttons, or another program holds the mouse.
- A single button does its usual job when you let go of it, so holding it down does not repeat a key.
- With two buttons, a chosen button held on its own reaches programs after 0.2 seconds, because sidevol waits for the other one. You may notice it in games. With letter keys, typing both quickly can count as holding them, so Ctrl, Alt or F keys are a better pick.
- It takes over the mouse, and the keyboard if you choose a key on it. Nothing you type is stored or sent anywhere. A device that input-remapper, keyd or a similar tool already holds cannot be shared.
- A keyboard key belongs to the device you chose it on. Some mice count as a different device with and without their cable; if a key stops working after switching, run the command again.
- Moving a finger on a touchpad does not change the volume, only a mouse does.
- On window managers such as Sway or i3, bind the volume keys to something, or set a step above 0.

Made and tested on GNOME with Wayland.

## License

[GPL-3.0-or-later](LICENSE), © 2026 Egehan Kara
