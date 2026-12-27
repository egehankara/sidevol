<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="처음에는 양쪽 옆 버튼을, 다음에는 하나만 누르고 있는 마우스. 앞으로 움직이면 소리가 커지고, 뒤로 움직이면 작아진다." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>마우스가 곧 볼륨 조절기입니다.</b><br>
  옆 버튼 두 개를, 원한다면 하나만 누른 채 마우스를 움직이면 볼륨이 따라옵니다.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <b>한국어</b> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Wayland와 X11에서 작동">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="systemd 필요">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="라이선스: GPL-3.0"></a>
</p>

## 설치

### Debian, Ubuntu

[최신 릴리스](https://github.com/egehankara/sidevol/releases/latest)에서 `.deb` 파일을 내려받은 뒤, 저장한 폴더에서 다음을 실행하세요.

```sh
sudo apt install ./sidevol_*_amd64.deb
```

64비트 Intel 및 AMD 컴퓨터용입니다. 제거하려면 `sudo apt remove sidevol`을, 설정까지 지우려면 `sudo apt purge sidevol`을 실행하세요.

### Arch

패키지로 빌드해 설치한 뒤 서비스를 시작하세요.

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

제거하려면 `sudo systemctl disable --now sidevol`을 실행한 다음 `sudo pacman -Rns sidevol`을 실행하세요.

### 다른 시스템, 소스에서 설치

1. 빌드에 필요한 것을 설치하세요.

   | 시스템 | 명령 |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. 빌드하고 설치하세요.

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

제거하려면 같은 폴더에서 `sudo make uninstall`을 실행하세요. 설정도 지울지 물어봅니다.

어떤 방법으로 설치하든 이후에는 컴퓨터를 켤 때마다 자동으로 시작됩니다. 나중에 연결한 마우스도 작동합니다. 이 방법들 중 하나만 사용하세요.

## 사용법

**버튼 두 개(기본값):** 옆 버튼 두 개(뒤로 + 앞으로)를 누른 채 마우스를 움직이세요. 앞으로 밀면 커지고 뒤로 당기면 작아집니다. 포인터는 제자리에 있습니다. 하나씩 누르면 옆 버튼은 평소처럼 작동합니다.

**버튼 하나:** `sidevol single`을 실행하고 원하는 버튼을 이름이 나타날 때까지 누르고 있으세요. 그다음부터는 그 버튼을 누른 채 마우스를 움직이면 됩니다. 움직이지 않고 떼면 평소처럼 작동합니다. `sidevol keybinds`로 다시 두 버튼을 쓸 수 있습니다.

**다른 버튼:** `sidevol keybinds`는 두 개를 차례로, `sidevol single`은 하나를 물어봅니다. 마우스 버튼, 키보드 키, Ctrl+C 같은 조합을 보내는 마우스 버튼을 모두 쓸 수 있습니다. 왼쪽 클릭, 오른쪽 클릭, Esc만 쓸 수 없습니다.

## 설정

변경 사항은 바로 적용됩니다. 명령의 첫 두 글자만 입력해도 됩니다.

| 명령 | 줄임 | 기능 | 기본값 |
|---|---|---|---|
| `sidevol` | | 현재 설정을 표시 | |
| `sidevol vertical` | `ve` | 앞 = 크게, 뒤 = 작게 | 예 |
| `sidevol horizontal` | `ho` | 오른쪽 = 크게, 왼쪽 = 작게 | |
| `sidevol sensitivity 20` | `se 20` | 1~100, 클수록 조금만 움직여도 됨 | `10` |
| `sidevol step 2` | `st 2` | 볼륨 한 단계의 퍼센트, 1~100. `0` = 데스크톱 자체 단계 | `0` |
| `sidevol keybinds` | `ke` | 버튼이나 키 두 개를 눌러서 선택 | 뒤로 + 앞으로 |
| `sidevol single` | `si` | 버튼이나 키 하나만 사용, 눌러서 선택 | 끔 |
| `sidevol help` | `he` | 명령 목록을 표시 | |

단계가 0보다 크면 볼륨은 `wpctl`(PipeWire와 WirePlumber)로 조절되고 100%에서 멈추며 볼륨 표시가 나타나지 않습니다. GNOME에서 볼륨 표시를 유지하려면 `0`으로 두고 GNOME 자체 단계를 바꾸세요. 이 값은 키보드의 볼륨 키에도 적용됩니다.

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## 알아두면 좋은 점

- 아무 일도 일어나지 않나요? `sidevol`을 실행하세요. 서비스가 실행 중이 아니거나, 연결된 장치에 선택한 버튼이 없거나, 다른 프로그램이 마우스를 점유하고 있으면 설정 아래에 알려 줍니다.
- 버튼을 하나만 쓰면 평소 기능은 버튼을 뗄 때 실행되므로, 누르고 있어도 키가 반복 입력되지 않습니다.
- 버튼을 두 개 쓰면 선택한 버튼 하나만 누르고 있을 때 프로그램에 0.2초 늦게 전달됩니다. sidevol이 다른 버튼을 기다리기 때문이며, 게임에서는 느껴질 수 있습니다. 글자 키를 고르면 둘을 빠르게 입력할 때 누르고 있는 것으로 처리될 수 있으니 Ctrl, Alt, F 키가 더 좋습니다.
- sidevol은 마우스를 점유하고, 키보드의 키를 선택하면 키보드도 점유합니다. 입력한 내용은 저장되거나 전송되지 않습니다. input-remapper, keyd 같은 도구가 이미 점유한 장치는 함께 쓸 수 없습니다.
- 키보드 키는 선택할 때 사용한 장치에 묶입니다. 일부 마우스는 유선일 때와 무선일 때 다른 장치로 인식됩니다. 전환한 뒤 키가 작동하지 않으면 명령을 다시 실행하세요.
- 볼륨은 마우스로만 바뀌며, 터치패드에서 손가락을 움직여도 바뀌지 않습니다.
- Sway나 i3 같은 창 관리자에서는 볼륨 키에 동작을 지정하거나 단계를 0보다 크게 설정하세요.

GNOME(Wayland)에서 만들고 테스트했습니다.

## 라이선스

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
