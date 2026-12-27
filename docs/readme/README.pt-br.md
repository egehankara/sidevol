<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Um mouse, primeiro com os dois botões laterais pressionados e depois com apenas um. Movê-lo para a frente aumenta o volume; para trás diminui." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Seu mouse é o botão de volume.</b><br>
  Segure os dois botões laterais, ou só um, se preferir, mova o mouse e o volume acompanha.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <b>Português (Brasil)</b> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Funciona no Wayland e no X11">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="Precisa do systemd">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Licença: GPL-3.0"></a>
</p>

## Instalação

### Debian, Ubuntu

Baixe o arquivo `.deb` da [versão mais recente](https://github.com/egehankara/sidevol/releases/latest) e, na pasta em que você o salvou, execute:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

É para computadores Intel e AMD de 64 bits. Para remover, execute `sudo apt remove sidevol`, ou `sudo apt purge sidevol` para apagar também as suas configurações.

### Arch

Compile e instale o pacote e depois inicie o serviço:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Para remover, execute `sudo systemctl disable --now sidevol` e depois `sudo pacman -Rns sidevol`.

### Outros sistemas, a partir do código-fonte

1. Instale o que é necessário para compilar:

   | Sistema | Comando |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Compile e instale:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Para remover, execute `sudo make uninstall` na mesma pasta; ele pergunta se você também quer apagar as suas configurações.

Seja qual for a forma de instalação, depois o sidevol inicia sozinho sempre que o computador é ligado. Um mouse conectado mais tarde também funciona. Use só uma dessas formas.

## Uso

**Dois botões (padrão):** segure os dois botões laterais (voltar + avançar) e mova o mouse: para a frente aumenta, para trás diminui. O ponteiro fica onde está. Pressionados um de cada vez, os botões laterais funcionam como sempre.

**Um botão:** execute `sidevol single` e segure o botão que você quer até o nome aparecer. Depois disso, basta segurá-lo e mover o mouse. Se você soltar sem mover, ele faz o de sempre. `sidevol keybinds` volta para os dois botões.

**Outros botões:** `sidevol keybinds` pede dois, um depois do outro, e `sidevol single` pede um. Servem botões do mouse, teclas do teclado e botões do mouse que enviam uma combinação como Ctrl+C. Só não dá para usar o clique esquerdo, o clique direito e o Esc.

## Configurações

As mudanças valem na hora. As duas primeiras letras de um comando bastam.

| Comando | Curto | O que faz | Padrão |
|---|---|---|---|
| `sidevol` | | mostra as configurações atuais | |
| `sidevol vertical` | `ve` | para a frente = mais alto, para trás = mais baixo | sim |
| `sidevol horizontal` | `ho` | direita = mais alto, esquerda = mais baixo | |
| `sidevol sensitivity 20` | `se 20` | de 1 a 100, maior = precisa de menos movimento | `10` |
| `sidevol step 2` | `st 2` | porcentagem por passo de volume, de 1 a 100; `0` = o passo do próprio ambiente gráfico | `0` |
| `sidevol keybinds` | `ke` | escolher dois botões ou teclas pressionando-os | voltar + avançar |
| `sidevol single` | `si` | usar só um botão ou tecla, escolhido ao pressioná-lo | desligado |
| `sidevol help` | `he` | lista os comandos | |

Com um passo acima de 0, o volume é ajustado pelo `wpctl` (PipeWire com WirePlumber), para em 100% e não mostra o indicador. Para manter o indicador no GNOME, deixe em `0` e mude o passo do próprio GNOME, que também vale para as teclas de volume do teclado:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Bom saber

- Nada acontece? Execute `sidevol`: abaixo das configurações ele avisa se o serviço não está rodando, se nenhum dispositivo conectado tem os botões escolhidos ou se outro programa está ocupando o mouse.
- Um botão único faz o de sempre quando você o solta, então segurá-lo não repete a tecla.
- Com dois botões, um botão escolhido que é segurado sozinho chega aos programas após 0,2 segundo, porque o sidevol espera o outro. Em jogos dá para notar. Com letras, digitar as duas depressa pode contar como segurá-las, então Ctrl, Alt ou as teclas F são uma escolha melhor.
- O sidevol assume o controle do mouse, e do teclado se você escolher uma tecla nele. Nada do que você digita é salvo ou enviado. Um dispositivo já ocupado pelo input-remapper, keyd ou uma ferramenta parecida não pode ser compartilhado.
- Uma tecla do teclado pertence ao dispositivo em que você a escolheu. Alguns mouses contam como um dispositivo diferente com e sem o cabo; se uma tecla parar de funcionar depois da troca, execute o comando de novo.
- Só um mouse muda o volume; mover o dedo no touchpad não muda.
- Em gerenciadores de janelas como Sway ou i3, associe algo às teclas de volume ou defina um passo acima de 0.

Feito e testado no GNOME com Wayland.

## Licença

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
