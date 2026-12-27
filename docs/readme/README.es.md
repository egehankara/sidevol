<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Un ratón, primero con los dos botones laterales pulsados y después con uno solo. Moverlo hacia delante sube el volumen; hacia atrás lo baja." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Tu ratón es la rueda del volumen.</b><br>
  Mantén pulsados los dos botones laterales, o solo uno si lo prefieres, mueve el ratón y el volumen lo sigue.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <b>Español</b> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Funciona en Wayland y X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Necesita systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Licencia: GPL-3.0"></a>
</p>

## Instalación

### Debian, Ubuntu

Descarga el archivo `.deb` de la [última versión](https://github.com/egehankara/sidevol/releases/latest) y, en la carpeta donde lo guardaste, ejecuta:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

Es para ordenadores Intel y AMD de 64 bits. Para quitarlo, ejecuta `sudo apt remove sidevol`, o `sudo apt purge sidevol` para borrar también tus ajustes.

### Arch

Compila e instala el paquete y después inicia el servicio:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Para quitarlo, ejecuta `sudo systemctl disable --now sidevol` y después `sudo pacman -Rns sidevol`.

### Otros sistemas, desde el código fuente

1. Instala lo necesario para compilar:

   | Sistema | Comando |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Compila e instala:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Para quitarlo, ejecuta `sudo make uninstall` en la misma carpeta; pregunta si también quieres borrar tus ajustes.

Lo instales como lo instales, después sidevol arranca solo cada vez que inicias el ordenador. Un ratón conectado más tarde también funciona. Usa solo una de estas formas.

## Uso

**Dos botones (por defecto):** mantén pulsados los dos botones laterales (atrás + adelante) y mueve el ratón: hacia delante sube, hacia atrás baja. El puntero se queda donde está. Pulsados de uno en uno, los botones laterales funcionan como siempre.

**Un solo botón:** ejecuta `sidevol single` y mantén pulsado el botón que quieras hasta que aparezca su nombre. A partir de ahí, basta con mantenerlo pulsado y mover el ratón. Si lo sueltas sin mover, hace lo de siempre. `sidevol keybinds` vuelve a los dos botones.

**Otros botones:** `sidevol keybinds` pide dos, uno después del otro, y `sidevol single` pide uno. Sirven los botones del ratón, las teclas del teclado y los botones del ratón que envían una combinación como Ctrl+C. Solo quedan fuera el clic izquierdo, el clic derecho y Esc.

## Ajustes

Los cambios se aplican al momento. Bastan las dos primeras letras de un comando.

| Comando | Corto | Qué hace | Por defecto |
|---|---|---|---|
| `sidevol` | | muestra los ajustes actuales | |
| `sidevol vertical` | `ve` | adelante = más alto, atrás = más bajo | sí |
| `sidevol horizontal` | `ho` | derecha = más alto, izquierda = más bajo | |
| `sidevol sensitivity 20` | `se 20` | de 1 a 100, más alto = hace falta menos movimiento | `10` |
| `sidevol step 2` | `st 2` | porcentaje por paso de volumen, de 1 a 100; `0` = el paso propio del escritorio | `0` |
| `sidevol keybinds` | `ke` | elegir dos botones o teclas pulsándolos | atrás + adelante |
| `sidevol single` | `si` | usar un solo botón o tecla, elegido al pulsarlo | desactivado |
| `sidevol help` | `he` | muestra la lista de comandos | |

Con un paso mayor que 0, el volumen se ajusta con `wpctl` (PipeWire con WirePlumber), se detiene en el 100 % y no muestra ningún indicador. Para conservar el indicador en GNOME, déjalo en `0` y cambia el paso del propio GNOME, que también afecta a las teclas de volumen del teclado:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Conviene saber

- ¿No pasa nada? Ejecuta `sidevol`: debajo de los ajustes avisa si el servicio no está en marcha, si ningún dispositivo conectado tiene los botones elegidos o si otro programa está ocupando el ratón.
- Un botón único hace su función habitual al soltarlo, así que mantenerlo pulsado no repite la tecla.
- Con dos botones, si mantienes pulsado solo uno de los elegidos, llega a los programas tras 0,2 segundos, porque sidevol espera al otro. En los juegos puede notarse. Con letras, escribir las dos deprisa puede contar como mantenerlas pulsadas, así que es mejor elegir Ctrl, Alt o las teclas F.
- sidevol toma el control del ratón, y del teclado si eliges una tecla en él. Nada de lo que escribes se guarda ni se envía. No se puede compartir un dispositivo que ya ocupa input-remapper, keyd o una herramienta parecida.
- Una tecla del teclado pertenece al dispositivo en el que la elegiste. Algunos ratones cuentan como un dispositivo distinto con cable y sin él; si una tecla deja de funcionar al cambiar, ejecuta el comando otra vez.
- Solo un ratón cambia el volumen; mover un dedo por el panel táctil no lo hace.
- En gestores de ventanas como Sway o i3, asigna algo a las teclas de volumen o pon un paso mayor que 0.

Hecho y probado en GNOME con Wayland.

## Licencia

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
