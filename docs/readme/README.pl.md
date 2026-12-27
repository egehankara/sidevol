<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Mysz, najpierw z wciśniętymi dwoma bocznymi przyciskami, potem tylko z jednym. Ruch do przodu zwiększa głośność, a do tyłu ją zmniejsza." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Twoja mysz to pokrętło głośności.</b><br>
  Przytrzymaj oba boczne przyciski albo, jeśli wolisz, tylko jeden, poruszaj myszą, a głośność podąży za nią.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <b>Polski</b> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Działa w Wayland i X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Wymaga systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Licencja: GPL-3.0"></a>
</p>

## Instalacja

### Debian, Ubuntu

Pobierz plik `.deb` z [najnowszego wydania](https://github.com/egehankara/sidevol/releases/latest), a potem w folderze, w którym go zapisano, wpisz:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

Pakiet jest przeznaczony dla 64-bitowych komputerów z procesorem Intel lub AMD. Aby usunąć program, wpisz `sudo apt remove sidevol`, a żeby usunąć też ustawienia, `sudo apt purge sidevol`.

### Arch

Zbuduj i zainstaluj pakiet, a potem uruchom usługę:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Aby usunąć program, wpisz `sudo systemctl disable --now sidevol`, a potem `sudo pacman -Rns sidevol`.

### Inne systemy, ze źródeł

1. Zainstaluj to, co jest potrzebne do kompilacji:

   | System | Polecenie |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Skompiluj i zainstaluj:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Aby usunąć program, wpisz `sudo make uninstall` w tym samym folderze; polecenie zapyta, czy usunąć też ustawienia.

Niezależnie od sposobu instalacji sidevol uruchamia się potem sam przy każdym starcie komputera. Mysz podłączona później też działa. Użyj tylko jednego z tych sposobów.

## Używanie

**Dwa przyciski (domyślnie):** przytrzymaj oba boczne przyciski (wstecz + dalej) i poruszaj myszą: do przodu jest głośniej, do tyłu ciszej. Wskaźnik zostaje na miejscu. Naciskane pojedynczo, boczne przyciski działają tak jak zawsze.

**Jeden przycisk:** wpisz `sidevol single` i przytrzymaj wybrany przycisk, aż pojawi się jego nazwa. Od tej pory wystarczy go przytrzymać i poruszać myszą. Jeśli puścisz go bez ruchu, zadziała jak zwykle. `sidevol keybinds` przywraca dwa przyciski.

**Inne przyciski:** `sidevol keybinds` prosi po kolei o dwa, a `sidevol single` o jeden. Działają przyciski myszy, klawisze klawiatury i przyciski myszy, które wysyłają skrót, np. Ctrl+C. Nie można użyć tylko lewego i prawego przycisku myszy oraz Esc.

## Ustawienia

Zmiany działają od razu. Wystarczą dwie pierwsze litery polecenia.

| Polecenie | Skrót | Co robi | Domyślnie |
|---|---|---|---|
| `sidevol` | | pokazuje bieżące ustawienia | |
| `sidevol vertical` | `ve` | do przodu = głośniej, do tyłu = ciszej | tak |
| `sidevol horizontal` | `ho` | w prawo = głośniej, w lewo = ciszej | |
| `sidevol sensitivity 20` | `se 20` | od 1 do 100, więcej = wystarczy mniejszy ruch | `10` |
| `sidevol step 2` | `st 2` | procent na krok głośności, od 1 do 100; `0` = własny krok środowiska | `0` |
| `sidevol keybinds` | `ke` | wybór dwóch przycisków lub klawiszy przez ich naciśnięcie | wstecz + dalej |
| `sidevol single` | `si` | używa tylko jednego przycisku lub klawisza, wybranego przez naciśnięcie | wył. |
| `sidevol help` | `he` | wyświetla listę poleceń | |

Przy kroku większym niż 0 głośność jest ustawiana przez `wpctl` (PipeWire z WirePlumber), zatrzymuje się na 100%, a wskaźnik głośności się nie pojawia. Aby zachować wskaźnik w GNOME, zostaw `0` i zmień krok samego GNOME; dotyczy on też klawiszy głośności na klawiaturze:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Warto wiedzieć

- Nic się nie dzieje? Wpisz `sidevol`: pod ustawieniami zobaczysz informację, jeśli usługa nie działa, żadne podłączone urządzenie nie ma wybranych przycisków albo mysz jest zajęta przez inny program.
- Pojedynczy przycisk wykonuje swoje zwykłe zadanie, gdy go puścisz, więc przytrzymanie nie powtarza klawisza.
- Przy dwóch przyciskach wybrany przycisk przytrzymany osobno dociera do programów po 0,2 sekundy, bo sidevol czeka na drugi. W grach może to być zauważalne. Przy literach szybkie wpisanie obu może zostać uznane za przytrzymanie, więc lepiej wybrać Ctrl, Alt lub klawisze F.
- sidevol przejmuje mysz, a jeśli wybierzesz klawisz na klawiaturze, także klawiaturę. Nic, co piszesz, nie jest zapisywane ani nigdzie wysyłane. Nie można współdzielić urządzenia, które jest już zajęte przez input-remapper, keyd lub podobne narzędzie.
- Klawisz jest przypisany do urządzenia, na którym go wybrano. Niektóre myszy z kablem i bez niego są widziane jako różne urządzenia; jeśli po przełączeniu klawisz przestanie działać, uruchom polecenie ponownie.
- Głośność zmienia tylko mysz, przesuwanie palcem po touchpadzie jej nie zmienia.
- W menedżerach okien takich jak Sway czy i3 przypisz coś do klawiszy głośności albo ustaw krok większy niż 0.

Stworzone i sprawdzone w GNOME z Wayland.

## Licencja

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
