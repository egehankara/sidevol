<p align="center">
  <picture>
    <source media="(prefers-color-scheme: light)" srcset="../demo-light.webp">
    <img src="../demo-dark.webp" alt="Önce iki yan tuşu, sonra yalnızca biri basılı bir fare. Fare ileri gidince ses açılıyor, geri gidince kısılıyor." width="540">
  </picture>
</p>

<h1 align="center">sidevol</h1>

<p align="center">
  <b>Ses düğmen artık faren.</b><br>
  İki yan tuşa birlikte ya da istersen tek tuşa bas, fareyi oynat, ses peşinden gelsin.
</p>

<p align="center">
  <a href="../../README.md">English</a> · <b>Türkçe</b> · <a href="README.ru.md">Русский</a> · <a href="README.pl.md">Polski</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.es.md">Español</a> · <a href="README.pt-br.md">Português (Brasil)</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.zh.md">简体中文</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-Linux-4493f8" alt="Platform: Linux">
  <img src="https://img.shields.io/badge/works_on-Wayland_%7C_X11-4493f8" alt="Wayland ve X11'de çalışır">
  <img src="https://img.shields.io/badge/needs-systemd-555" alt="systemd gerekir">
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-555" alt="Lisans: GPL-3.0"></a>
</p>

## Kurulum

### Debian, Ubuntu

[Son sürümden](https://github.com/egehankara/sidevol/releases/latest) `.deb` dosyasını indir, sonra indirdiğin klasörde:

```sh
sudo apt install ./sidevol_*_amd64.deb
```

64 bit Intel ve AMD bilgisayarlar içindir. Kaldırmak için `sudo apt remove sidevol`, ayarlarını da silmek için `sudo apt purge sidevol` yaz.

### Arch

Paket olarak derleyip kur, sonra başlat:

```sh
sudo pacman -S --needed git base-devel
git clone https://github.com/egehankara/sidevol
cd sidevol/aur
makepkg -si
sudo systemctl enable --now sidevol
```

Kaldırmak için önce `sudo systemctl disable --now sidevol`, sonra `sudo pacman -Rns sidevol` yaz.

### Diğer sistemler, kaynaktan

1. Derlemek için gerekenleri kur:

   | Sistem | Komut |
   |---|---|
   | Debian, Ubuntu | `sudo apt install git build-essential pkg-config libevdev-dev libsystemd-dev` |
   | Fedora | `sudo dnf install git gcc make pkgconf libevdev-devel systemd-devel` |
   | Arch | `sudo pacman -S git base-devel libevdev` |

2. Derle ve kur:

   ```sh
   git clone https://github.com/egehankara/sidevol
   cd sidevol
   make
   sudo make install
   ```

Kaldırmak için aynı klasörde `sudo make uninstall` yaz; ayarların da silinsin mi diye sorar.

Hangi yolla kurarsan kur, sonrasında bilgisayar her açıldığında kendiliğinden başlar. Sonradan taktığın fare de çalışır. Bu yollardan yalnızca birini kullan.

## Kullanım

**İki tuş (varsayılan):** iki yan tuşa (geri + ileri) birlikte bas ve fareyi oynat: ileri itince ses açılır, geri çekince kısılır. İmleç yerinde kalır. Tek tek basınca yan tuşlar eskisi gibi çalışır.

**Tek tuş:** `sidevol single` yaz ve istediğin tuşu adı ekrana gelene kadar basılı tut. Artık onu basılı tutup fareyi oynatman yeter. Oynatmadan bırakırsan tuş normal işini yapar. `sidevol keybinds` ile iki tuşa dönersin.

**Başka tuşlar:** `sidevol keybinds` sırayla iki tuş ister, `sidevol single` tek tuş. Fare tuşu, klavye tuşu ve Ctrl+C gibi birleşik tuş gönderen fare tuşu olur. Yalnızca sol tık, sağ tık ve Esc olmaz.

## Ayarlar

Değişiklikler hemen uygulanır. Komutların ilk iki harfi yeter.

| Komut | Kısası | Ne yapar | Varsayılan |
|---|---|---|---|
| `sidevol` | | şu anki ayarları gösterir | |
| `sidevol vertical` | `ve` | ileri = aç, geri = kıs | evet |
| `sidevol horizontal` | `ho` | sağ = aç, sol = kıs | |
| `sidevol sensitivity 20` | `se 20` | 1-100, büyük sayı = daha az hareket yeter | `10` |
| `sidevol step 2` | `st 2` | adım başına yüzde, 1-100; `0` = masaüstünün kendi adımı | `0` |
| `sidevol keybinds` | `ke` | iki fare ya da klavye tuşunu, onlara basarak seçersin | geri + ileri |
| `sidevol single` | `si` | tek fare ya da klavye tuşu kullanırsın, ona basarak seçersin | kapalı |
| `sidevol help` | `he` | komutları listeler | |

Adım 0'dan büyükse ses `wpctl` ile (PipeWire ve WirePlumber) ayarlanır, %100'de durur ve ses göstergesi çıkmaz. GNOME'da gösterge kalsın istersen `0` bırakıp GNOME'un kendi adımını değiştir; bu klavyedeki ses tuşlarını da etkiler:

```sh
gsettings set org.gnome.settings-daemon.plugins.media-keys volume-step 2
```

## Bilmen gerekenler

- Hiçbir şey olmuyor mu? `sidevol` yaz: servis çalışmıyorsa, seçilen tuşlar takılı hiçbir aygıtta yoksa ya da fareyi başka bir program tutuyorsa ayarların altında söyler.
- Tek tuş seçince o tuş normal işini sen bırakınca yapar, bu yüzden basılı tutunca harf tekrarlamaz.
- İki tuş seçince birini tek başına basılı tutunca programlara 0,2 saniye geç ulaşır, çünkü sidevol öbür tuşu bekler. Oyunda fark edebilirsin. Harf seçersen ikisini hızlı yazmak basılı tutmak sayılabilir; Ctrl, Alt ya da F tuşları daha uygun.
- Fareyi, klavyeden tuş seçersen klavyeyi de kendi üstüne alır. Yazdıkların hiçbir yere kaydedilmez, gönderilmez. input-remapper ve keyd gibi bir aracın tuttuğu aygıtı paylaşamaz.
- Klavye tuşu, seçtiğin aygıta bağlıdır. Bazı fareler kabloluyken ve kablosuzken farklı aygıt sayılır; geçiş yapınca tuş çalışmazsa komutu yeniden çalıştır.
- Sesi yalnızca fare değiştirir, touchpad'de parmak gezdirmek değiştirmez.
- Sway ve i3 gibi pencere yöneticilerinde ses tuşlarına bir görev ata ya da adımı 0'dan büyük yap.

GNOME ve Wayland üzerinde yapıldı ve denendi.

## Lisans

[GPL-3.0-or-later](../../LICENSE), © 2026 Egehan Kara
