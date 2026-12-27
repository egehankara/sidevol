<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="一只鼠标，先按住两个侧键，然后只按住一个。向前移动时音量增大，向后移动时音量减小。" width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>你的鼠标就是音量旋钮。</b><br>
  按住两个侧键（也可以只用一个）并移动鼠标，音量随之变化。
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <b>简体中文</b>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="支持 Wayland 和 X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="需要 systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="许可证：GPL-3.0"></a>
</p>

## 安装

### Debian, Ubuntu

从[最新版本](https://github.com/egehankara/sidevol/releases/latest)下载 `.deb` 文件，然后在保存它的文件夹中运行：

```sh
sudo apt install ./sidevol_*_amd64.deb
```

适用于 64 位 Intel 和 AMD 电脑。要卸载，请运行 `sudo apt remove sidevol`；要同时删除设置，请运行 `sudo apt purge sidevol`。

### Arch

编译并安装软件包，然后启动服务：

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

要卸载，请先运行 `sudo systemctl disable --now sidevol`，再运行 `sudo pacman -Rns sidevol`。

### 其他系统，从源代码安装

1. 安装编译所需的软件：

   | 系统 | 命令 |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. 编译并安装：

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

要卸载，请在同一文件夹中运行 `sudo make uninstall`；它会询问是否同时删除设置。

无论用哪种方式安装，之后每次开机都会自动启动。之后再接入的鼠标同样可用。这些方式只用其中一种。

## 使用

**两个按键（默认）：** 按住两个侧键（后退 + 前进）并移动鼠标：向前音量增大，向后音量减小。指针会停在原处。单独按下时，侧键和平时一样工作。

**一个按键：** 运行 `sidevol single`，按住想用的按键，直到显示其名称。之后只需按住它并移动鼠标。如果没有移动就松开，它会照常工作。运行 `sidevol keybinds` 可恢复为两个按键。

**其他按键：** `sidevol keybinds` 会依次询问两个按键，`sidevol single` 只询问一个。鼠标按键、键盘按键，以及会发送 Ctrl+C 这类组合键的鼠标按键都可以使用。只有左键、右键和 Esc 不能使用。

## 设置

更改会立即生效。只输入命令的前两个字母即可。

| 命令 | 简写 | 作用 | 默认值 |
|---|---|---|---|
| `sidevol` | | 显示当前设置 | |
| `sidevol vertical` | `ve` | 向前 = 增大，向后 = 减小 | 是 |
| `sidevol horizontal` | `ho` | 向右 = 增大，向左 = 减小 | |
| `sidevol sensitivity 20` | `se 20` | 1 到 100，数值越大，需要的移动越少 | `10` |
| `sidevol step 2` | `st 2` | 每一级音量的百分比，1 到 100；`0` = 使用桌面自身的步长 | `0` |
| `sidevol keybinds` | `ke` | 通过按下来选择两个按键 | 后退 + 前进 |
| `sidevol single` | `si` | 只使用一个按键，通过按下来选择 | 关 |
| `sidevol help` | `he` | 列出所有命令 | |

步长大于 0 时，音量通过 `wpctl`（PipeWire 和 WirePlumber）调节，最高到 100%，并且不显示音量提示。如果想在 GNOME 上保留提示，请保持为 `0`，并修改 GNOME 自身的步长，它也会影响键盘上的音量键：

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## 须知

- 没有反应？运行 `sidevol`：如果服务没有运行、已连接的设备都没有所选按键，或者鼠标被其他程序占用，它会在设置下方说明。
- 只用一个按键时，它会在松开时执行原本的功能，因此按住不会重复输入。
- 使用两个按键时，单独按住其中一个会延迟 0.2 秒才传给程序，因为 sidevol 在等待另一个。在游戏中可能会有所察觉。如果选择字母键，快速输入这两个字母可能会被当作按住，因此 Ctrl、Alt 或 F 键更合适。
- sidevol 会占用鼠标；如果你选择了键盘上的按键，也会占用键盘。你输入的内容不会被保存，也不会被发送到任何地方。已被 input-remapper、keyd 或类似工具占用的设备无法共用。
- 键盘按键与选择它时所用的设备绑定。有些鼠标在有线和无线模式下会被视为不同的设备；如果切换后按键失效，请重新运行该命令。
- 只有鼠标能改变音量，在触摸板上移动手指不会改变音量。
- 在 Sway 或 i3 等窗口管理器中，请为音量键绑定操作，或将步长设为大于 0。

在 GNOME（Wayland）上开发并测试。

## 许可证

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
