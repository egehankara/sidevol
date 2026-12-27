<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Eine Maus, erst mit beiden gedrückten Seitentasten, dann mit nur einer. Nach vorne wird es lauter, nach hinten leiser." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Deine Maus ist der Lautstärkeregler.</b><br>
  Halte beide Seitentasten oder, wenn du magst, nur eine gedrückt, bewege die Maus, und die Lautstärke folgt.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <b>Deutsch</b> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Funktioniert mit Wayland und X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Benötigt systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Lizenz: GPL-3.0"></a>
</p>

## Installation

### Debian, Ubuntu

Lade die `.deb`-Datei aus der [neuesten Version](https://github.com/egehankara/sidevol/releases/latest) herunter und führe dann in dem Ordner, in dem sie liegt, Folgendes aus:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

Das Paket ist für 64-Bit-Computer mit Intel oder AMD. Zum Entfernen `sudo apt remove sidevol` ausführen, oder `sudo apt purge sidevol`, um auch deine Einstellungen zu löschen.

### Arch

Baue und installiere es als Paket und starte dann den Dienst:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Zum Entfernen erst `sudo systemctl disable --now sidevol` ausführen, dann `sudo pacman -Rns sidevol`.

### Andere Systeme, aus dem Quellcode

1. Installiere, was zum Kompilieren nötig ist:

   | System | Befehl |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Kompiliere und installiere es:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Zum Entfernen `sudo make uninstall` im selben Ordner ausführen; der Befehl fragt, ob auch deine Einstellungen gelöscht werden sollen.

Egal, wie du es installierst: Danach startet sidevol bei jedem Systemstart von selbst. Eine später angeschlossene Maus funktioniert auch. Nutze nur einen dieser Wege.

## Benutzung

**Zwei Tasten (Standard):** Halte beide Seitentasten (zurück + vor) gedrückt und bewege die Maus: nach vorne wird es lauter, nach hinten leiser. Der Zeiger bleibt, wo er ist. Einzeln gedrückt funktionieren die Seitentasten wie immer.

**Eine Taste:** Führe `sidevol single` aus und halte die gewünschte Taste gedrückt, bis ihr Name erscheint. Danach genügt es, sie zu halten und die Maus zu bewegen. Lässt du sie ohne Bewegung los, tut sie das Übliche. `sidevol keybinds` bringt die zwei Tasten zurück.

**Andere Tasten:** `sidevol keybinds` fragt nacheinander nach zwei Tasten, `sidevol single` nach einer. Maustasten, Tasten der Tastatur und Maustasten, die eine Kombination wie Strg+C senden, funktionieren alle. Nur Linksklick, Rechtsklick und Esc gehen nicht.

## Einstellungen

Änderungen gelten sofort. Die ersten zwei Buchstaben eines Befehls genügen.

| Befehl | Kurz | Was er macht | Standard |
|---|---|---|---|
| `sidevol` | | zeigt die aktuellen Einstellungen | |
| `sidevol vertical` | `ve` | nach vorne = lauter, nach hinten = leiser | ja |
| `sidevol horizontal` | `ho` | rechts = lauter, links = leiser | |
| `sidevol sensitivity 20` | `se 20` | 1 bis 100, höher = weniger Bewegung nötig | `10` |
| `sidevol step 2` | `st 2` | Prozent pro Lautstärkeschritt, 1 bis 100; `0` = der eigene Schritt des Desktops | `0` |
| `sidevol keybinds` | `ke` | zwei Tasten durch Drücken auswählen | zurück + vor |
| `sidevol single` | `si` | nur eine Taste benutzen, durch Drücken ausgewählt | aus |
| `sidevol help` | `he` | listet die Befehle auf | |

Bei einem Schritt über 0 wird die Lautstärke über `wpctl` (PipeWire mit WirePlumber) gesetzt, endet bei 100 % und zeigt keine Anzeige. Um die Anzeige in GNOME zu behalten, lass den Wert auf `0` und ändere den Schritt von GNOME selbst, der auch für die Lautstärketasten der Tastatur gilt:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Gut zu wissen

- Es passiert nichts? Führe `sidevol` aus: Unter den Einstellungen steht, wenn der Dienst nicht läuft, kein angeschlossenes Gerät die gewählten Tasten hat oder ein anderes Programm die Maus belegt.
- Eine einzelne Taste tut das Übliche erst beim Loslassen, daher wiederholt sie sich beim Halten nicht.
- Bei zwei Tasten kommt eine gewählte Taste, die allein gehalten wird, erst nach 0,2 Sekunden bei den Programmen an, weil sidevol auf die andere wartet. In Spielen kann das auffallen. Bei Buchstaben kann schnelles Tippen beider als Halten zählen, daher sind Strg, Alt oder F-Tasten die bessere Wahl.
- sidevol übernimmt die Maus und, wenn du dort eine Taste wählst, auch die Tastatur. Nichts, was du tippst, wird gespeichert oder irgendwohin gesendet. Ein Gerät, das input-remapper, keyd oder ein ähnliches Programm bereits belegt, kann nicht geteilt werden.
- Eine Taste der Tastatur gehört zu dem Gerät, auf dem du sie gewählt hast. Manche Mäuse gelten mit und ohne Kabel als verschiedene Geräte; wenn eine Taste nach dem Wechsel nicht mehr geht, führe den Befehl noch einmal aus.
- Nur eine Maus ändert die Lautstärke, ein Finger auf dem Touchpad nicht.
- Belege in Fenstermanagern wie Sway oder i3 die Lautstärketasten mit einer Aktion oder stelle einen Schritt über 0 ein.

Entwickelt und getestet unter GNOME mit Wayland.

## Lizenz

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
