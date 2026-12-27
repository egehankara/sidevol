<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="マウスの図。最初は両方のサイドボタン、次は片方だけを押したまま動かす。前に動かすと音量が上がり、後ろに動かすと下がる。" width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>マウスが音量つまみになります。</b><br>
  両方のサイドボタン、またはお好みで1つだけを押したままマウスを動かすと、音量がついてきます。
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <b>日本語</b> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Wayland と X11 で動作">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="systemd が必要">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="ライセンス: GPL-3.0"></a>
</p>

## インストール

### Debian, Ubuntu

[最新リリース](https://github.com/egehankara/sidevol/releases/latest)から `.deb` ファイルをダウンロードし、保存したフォルダーで次を実行します。

```sh
sudo apt install ./sidevol_*_amd64.deb
```

64ビットの Intel / AMD 用です。削除するには `sudo apt remove sidevol`、設定も消すには `sudo apt purge sidevol` を実行します。

### Arch

パッケージとしてビルドしてインストールし、サービスを開始します。

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

削除するには、`sudo systemctl disable --now sidevol` を実行してから `sudo pacman -Rns sidevol` を実行します。

### その他のシステム(ソースから)

1. ビルドに必要なものをインストールします。

   | システム | コマンド |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. ビルドしてインストールします。

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

削除するには、同じフォルダーで `sudo make uninstall` を実行します。設定も消すかどうか聞かれます。

どの方法でインストールしても、その後はパソコンの起動時に自動で始まります。後から接続したマウスでも使えます。これらの方法のうち、1つだけを使ってください。

## 使い方

**2つのボタン(初期設定):** 両方のサイドボタン(戻る+進む)を押したままマウスを動かします。前で音量が上がり、後ろで下がります。ポインターは動きません。1つずつ押したときは、サイドボタンはいつもどおり働きます。

**1つのボタン:** `sidevol single` を実行し、使いたいボタンを名前が表示されるまで押し続けます。あとは、それを押したままマウスを動かすだけです。動かさずに離すと、いつもの働きをします。`sidevol keybinds` で2つのボタンに戻せます。

**ほかのボタン:** `sidevol keybinds` では2つを順番に、`sidevol single` では1つを選びます。マウスのボタン、キーボードのキー、Ctrl+C のような組み合わせを送るマウスボタンが使えます。使えないのは左クリック、右クリック、Esc だけです。

## 設定

変更はすぐに反映されます。コマンドは最初の2文字だけでも使えます。

| コマンド | 短縮形 | 動作 | 初期値 |
|---|---|---|---|
| `sidevol` | | 現在の設定を表示 | |
| `sidevol vertical` | `ve` | 前 = 上げる、後ろ = 下げる | はい |
| `sidevol horizontal` | `ho` | 右 = 上げる、左 = 下げる | |
| `sidevol sensitivity 20` | `se 20` | 1〜100、大きいほど少ない動きで変わる | `10` |
| `sidevol step 2` | `st 2` | 音量1段階あたりのパーセント、1〜100。`0` = デスクトップ側の設定 | `0` |
| `sidevol keybinds` | `ke` | 2つのボタンやキーを、押して選ぶ | 戻る+進む |
| `sidevol single` | `si` | 1つのボタンやキーだけを使う(押して選ぶ) | オフ |
| `sidevol help` | `he` | コマンドの一覧を表示 | |

段階を0より大きくすると、音量は `wpctl`(PipeWire と WirePlumber)で変更され、100%で止まり、音量表示は出ません。GNOME で音量表示を残したい場合は `0` のままにして、GNOME 側の段階を変えてください。これはキーボードの音量キーにも影響します。

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## 知っておくとよいこと

- 何も起きないときは `sidevol` を実行してください。サービスが動いていない、選んだボタンを持つ機器が接続されていない、別のプログラムがマウスを占有している、といった場合は設定の下に表示されます。
- ボタンが1つの場合、いつもの働きは離したときに行われます。そのため、押し続けてもキーは連続入力されません。
- ボタンが2つの場合、選んだボタンを単独で押し続けると、sidevol がもう一方を待つため、プログラムには0.2秒遅れて届きます。ゲームでは気になるかもしれません。文字キーを選ぶと、2つを素早く打ったときに長押しと見なされることがあるので、Ctrl、Alt、F キーのほうが向いています。
- sidevol はマウスを占有します。キーボードのキーを選んだ場合はキーボードも占有します。入力した内容が保存されたり送信されたりすることはありません。input-remapper や keyd などがすでに占有している機器は共有できません。
- キーボードのキーは、選んだときの機器に結び付きます。マウスによっては、有線と無線で別の機器と見なされます。切り替えた後にキーが効かなくなったら、もう一度コマンドを実行してください。
- 音量が変わるのはマウスだけです。タッチパッドで指を動かしても変わりません。
- Sway や i3 などのウィンドウマネージャーでは、音量キーに動作を割り当てるか、段階を0より大きくしてください。

GNOME(Wayland)で開発し、動作を確認しています。

## ライセンス

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
