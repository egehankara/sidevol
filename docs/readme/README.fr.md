<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Une souris, d'abord avec ses deux boutons latéraux enfoncés, puis avec un seul. L'avancer augmente le volume, la reculer le baisse." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Votre souris est le bouton de volume.</b><br>
  Maintenez les deux boutons latéraux, ou un seul si vous préférez, bougez la souris, et le volume suit.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <b>Français</b> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Fonctionne avec Wayland et X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Nécessite systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Licence : GPL-3.0"></a>
</p>

## Installation

### Debian, Ubuntu

Téléchargez le fichier `.deb` de la [dernière version](https://github.com/egehankara/sidevol/releases/latest), puis, dans le dossier où vous l'avez enregistré :

```sh
sudo apt install ./sidevol_*_amd64.deb
```

Il est destiné aux ordinateurs Intel et AMD 64 bits. Pour le supprimer, lancez `sudo apt remove sidevol`, ou `sudo apt purge sidevol` pour effacer aussi vos réglages.

### Arch

Compilez et installez le paquet, puis démarrez le service :

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Pour le supprimer, lancez `sudo systemctl disable --now sidevol`, puis `sudo pacman -Rns sidevol`.

### Autres systèmes, depuis les sources

1. Installez ce qu'il faut pour compiler :

   | Système | Commande |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Compilez et installez :

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Pour le supprimer, lancez `sudo make uninstall` dans le même dossier ; la commande demande s'il faut aussi effacer vos réglages.

Quelle que soit la méthode, sidevol démarre ensuite tout seul à chaque démarrage de l'ordinateur. Une souris branchée plus tard fonctionne aussi. N'utilisez qu'une seule de ces méthodes.

## Utilisation

**Deux boutons (par défaut) :** maintenez les deux boutons latéraux (précédent + suivant) et bougez la souris : vers l'avant, c'est plus fort, vers l'arrière, moins fort. Le pointeur reste où il est. Pressés un par un, les boutons latéraux fonctionnent comme d'habitude.

**Un seul bouton :** lancez `sidevol single` et maintenez le bouton voulu jusqu'à ce que son nom apparaisse. Ensuite, il suffit de le maintenir et de bouger la souris. Si vous le relâchez sans bouger, il fait son travail habituel. `sidevol keybinds` rétablit les deux boutons.

**D'autres boutons :** `sidevol keybinds` en demande deux, l'un après l'autre, et `sidevol single` un seul. Les boutons de souris, les touches du clavier et les boutons de souris qui envoient une combinaison comme Ctrl+C fonctionnent tous. Seuls le clic gauche, le clic droit et Échap sont exclus.

## Réglages

Les changements s'appliquent aussitôt. Les deux premières lettres d'une commande suffisent.

| Commande | Abrégé | Effet | Par défaut |
|---|---|---|---|
| `sidevol` | | affiche les réglages actuels | |
| `sidevol vertical` | `ve` | avant = plus fort, arrière = moins fort | oui |
| `sidevol horizontal` | `ho` | droite = plus fort, gauche = moins fort | |
| `sidevol sensitivity 20` | `se 20` | de 1 à 100, plus haut = moins de mouvement nécessaire | `10` |
| `sidevol step 2` | `st 2` | pourcentage par cran de volume, de 1 à 100 ; `0` = le cran du bureau | `0` |
| `sidevol keybinds` | `ke` | choisir deux boutons ou touches en les pressant | précédent + suivant |
| `sidevol single` | `si` | n'utiliser qu'un bouton ou une touche, choisi en le pressant | désactivé |
| `sidevol help` | `he` | liste les commandes | |

Avec un cran supérieur à 0, le volume est réglé par `wpctl` (PipeWire avec WirePlumber), s'arrête à 100 % et n'affiche pas d'indicateur. Pour garder l'indicateur sous GNOME, laissez `0` et changez le cran de GNOME lui-même, qui vaut aussi pour les touches de volume du clavier :

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Bon à savoir

- Rien ne se passe ? Lancez `sidevol` : sous les réglages, il indique si le service est arrêté, si aucun appareil branché n'a les boutons choisis ou si un autre programme occupe la souris.
- Un bouton unique fait son travail habituel quand vous le relâchez ; le maintenir ne répète donc pas une touche.
- Avec deux boutons, un bouton choisi maintenu seul parvient aux programmes après 0,2 seconde, car sidevol attend l'autre. Cela peut se remarquer dans les jeux. Avec des lettres, taper vite les deux peut compter comme un maintien ; Ctrl, Alt ou les touches F conviennent mieux.
- sidevol prend le contrôle de la souris, et du clavier si vous y choisissez une touche. Rien de ce que vous tapez n'est enregistré ni envoyé. Un appareil déjà occupé par input-remapper, keyd ou un outil semblable ne peut pas être partagé.
- Une touche du clavier est liée à l'appareil sur lequel vous l'avez choisie. Certaines souris comptent comme un appareil différent avec et sans leur câble ; si une touche ne marche plus après le changement, relancez la commande.
- Seule une souris change le volume, pas un doigt sur le pavé tactile.
- Avec un gestionnaire de fenêtres comme Sway ou i3, associez une action aux touches de volume ou réglez un cran supérieur à 0.

Conçu et testé sous GNOME avec Wayland.

## Licence

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
