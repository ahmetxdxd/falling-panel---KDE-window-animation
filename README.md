# Painting Drop (Düşen Tablo) — KDE Plasma 6 KWin Effect

A native C++ **KDE Plasma 6 / KWin** window close animation effect that makes closing windows behave like a wall painting whose close-button screw just popped loose: the window swings around the opposite top corner with a subtle pendulum settle, detaches, and drops cleanly off the bottom of the screen under gravity at your monitor's full native refresh rate (60 / 120 / 144 / 240+ FPS).

> **Türkçe Özet:** Kapatılan pencerelerin, sanki kapatma tuşundaki vida sökülmüş bir tablo gibi karşı üst köşesinden hafifçe yamulup sallanarak yerçekimiyle ekranın altına düşmesini sağlayan, yerel C++ ile yazılmış tam monitör tazeleme hızlı (60/120/144+ FPS) açık kaynak KDE Plasma 6 KWin eklentisidir.

---

## Features / Özellikler

- **Silky-Smooth Native C++ `OffscreenEffect`:** Snapshots the closing window **once** into a single GPU texture (`< 0.1 ms` per frame), disables integer pixel-grid snapping (`RenderGeometry::VertexSnappingMode::None`) for true sub-pixel bilinear filtering, and locks animation timing to KWin's hardware VSync scanout clock (`OutputFrame::targetPageflipTime()`).
- **Two-Phase Realistic Physics / İki Aşamalı Gerçekçi Fizik:**
  1. **Unhinge / Tilt (Vida Sökülmesi):** The close-button corner gives way first; the window pivots around the opposite top corner with a subtle pendulum catch/settle.
  2. **Gravity Drop (Yerçekimiyle Düşüş):** The window smoothly detaches and accelerates downward ($y = \frac{1}{2} g t^2$) with natural extra spin all the way past the bottom edge of the screen.
- **Close-Button Side Aware:** Supports **Right** (KDE default — pivots around top-left), **Left** (macOS style — pivots around top-right), or **Random**.
- **Native KDE System Settings UI (KCM):** Customize duration, tilt angle, extra spin, tilt phase ratio, fall distance, close-button side, bottom fade-out, and optional open animation directly inside KDE System Settings.
- **Smart Filtering:** Automatically skips panels, docks, popups, notifications, OSDs, KRunner, Spectacle, Yakuake, and fullscreen apps.

---

## Dependencies / Gereksinimler

- **KDE Plasma 6** (KWin 6, Wayland or X11)
- CMake ≥ 3.20, C++20 compiler, Ninja (optional), Extra CMake Modules (ECM)
- Qt 6 (`Core`, `Gui`, `Widgets`, `DBus`), KDE Frameworks 6 (`CoreAddons`, `Config`, `KCMUtils`), KWin 6 development headers

### Arch Linux / CachyOS / EndeavourOS
```bash
sudo pacman -S --needed cmake ninja extra-cmake-modules kwin qt6-base kf6-kcoreaddons kf6-kconfig kf6-kcmutils
```

### Fedora
```bash
sudo dnf install cmake ninja-build gcc-c++ extra-cmake-modules kwin-devel qt6-qtbase-devel kf6-kcoreaddons-devel kf6-kconfig-devel kf6-kcmutils-devel
```

### Ubuntu / Kubuntu / KDE Neon (Plasma 6)
```bash
sudo apt install cmake ninja-build g++ extra-cmake-modules kwin-dev qt6-base-dev libkf6coreaddons-dev libkf6config-dev libkf6kcmutils-dev
```

---

## Installation / Kurulum

### Quick Install / Tek Komutla Kurulum
```bash
git clone https://github.com/USERNAME/kwin-effect-paintingdrop.git
cd kwin-effect-paintingdrop
chmod +x install.sh uninstall.sh
./install.sh
```

### Manual Build & Install (Without Running `install.sh`) / Manuel Kurulum
If you prefer to review and run every step yourself:
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
sudo cmake --install build
qdbus6 org.kde.KWin /KWin org.kde.KWin.reconfigure
qdbus6 org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin6_effect_paintingdrop
```

### Enabling the Effect / Eklentiyi Aktifleştirme
- **Plasma 6.4+:** Open **System Settings → Animations** (or run `kcmshell6 kcm_animations`) → **Window open/close animation** → select **Painting Drop**.
- **Plasma 6.0–6.3:** Open **System Settings → Window Management → Desktop Effects** → enable **Painting Drop**.

> **Note:** If KWin does not immediately pick up a newly installed native `.so` plugin on your session, log out and log back in once.

---

## Security & Why `sudo` Is Required / Güvenlik ve Neden `sudo` Gerekiyor?

> **TL;DR:** `sudo` is **only** used to copy the two freshly compiled `.so` plugin files into Qt 6's system plugin folder (`/usr/lib/qt6/plugins/kwin/effects/`). Everything is compiled locally on your machine from ~350 lines of readable C++ source code.

- **Why not `~/.local/share/kwin/effects/`?**  
  User-writable `~/.local/share/kwin/effects/` only supports JavaScript scripted effects (`AnimationEffect`), which suffer from low FPS and clipping on combined rotation + translation in Wayland. Native C++ KWin 6 compositor effects (`OffscreenEffect`) are loaded by `kwin_wayland` / `kwin_x11` from the system Qt 6 plugin directory (`/usr/lib/qt6/plugins/kwin/effects/plugins/` and `/usr/lib/qt6/plugins/kwin/effects/configs/`), which is owned by `root` on Linux.
- **Exact files installed with `sudo`:**
  1. `/usr/lib/qt6/plugins/kwin/effects/plugins/kwin6_effect_paintingdrop.so` (the compositor effect)
  2. `/usr/lib/qt6/plugins/kwin/effects/configs/kwin_paintingdrop_config.so` (the System Settings UI)
- **Full transparency:**
  - **100% open-source (`GPL-3.0-or-later`)** — no precompiled binaries, no obfuscated code, no network access, no telemetry, no background services or daemons.
  - You can audit the entire codebase in `src/` and `install.sh` in under 2 minutes, or build and install manually using the `cmake` commands above.
  - `./uninstall.sh` cleanly removes only those exact two `.so` files.

### Türkçe Açıklama: Neden `sudo` İstiyor? Güvenli mi?
- KDE KWin'de yalnızca JavaScript tabanlı efektler kullanıcı dizinine (`~/.local/share/`) kurulabilir; ancak JS motoru Wayland üzerinde döndürme + düşürme animasyonlarında düşük FPS ve yarıda kesilme sorunları yaşatır.
- Akıcı 60/120/144+ FPS çalışan **yerel C++ KWin eklentileri**, Linux'ta yalnızca sistemin Qt 6 eklenti dizininden (`/usr/lib/qt6/plugins/kwin/effects/`) yüklenir ve bu dizine yazmak için `sudo` yetkisi gerekir.
- `sudo` komutu **yalnızca** kendi bilgisayarınızda kaynak koddan derlenen şu iki dosyayı kopyalamak için kullanılır:
  - `/usr/lib/qt6/plugins/kwin/effects/plugins/kwin6_effect_paintingdrop.so`
  - `/usr/lib/qt6/plugins/kwin/effects/configs/kwin_paintingdrop_config.so`
- Projede hazır ikili dosya (binary), internet erişimi, telemetri veya arka plan servisi yoktur. `src/` klasöründeki tüm C++ kodunu ve `install.sh` dosyasını kurmadan önce rahatça inceleyebilir, isterseniz script yerine yukarıdaki manuel `cmake` komutlarıyla kurabilirsiniz.

---

## Configuration / Ayarlar

Click the **Configure** (gear) button next to **Painting Drop** in System Settings:

| Setting | Default | Description |
|---|---|---|
| **Total Duration** | Auto (Global Speed) | Total animation length in ms (`0` uses gravity-calibrated duration scaled smoothly with KDE's global animation speed) |
| **Initial Tilt Angle** | `18.0°` | How far the window tilts during the screw-pop phase |
| **Extra Rotation While Falling** | `20.0°` | Additional spin accumulated during the gravity fall |
| **Tilt Phase Ratio** | `34%` | Portion of total duration spent tilting before dropping |
| **Fall Distance** | Auto (Off Screen) | Custom drop distance in px (`0` drops completely past the bottom edge) |
| **Close Button Side** | Right | `Right` (pivots top-left), `Left` (pivots top-right), or `Random` |
| **Fade Out Near Bottom** | Enabled | Gently fades out only during the final 42% of the fall |
| **Animate Window Open** | Enabled | Subtle smooth pop-in animation when opening windows |

---

## Uninstall / Kaldırma

```bash
./uninstall.sh
```

---

## License / Lisans

Licensed under the **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`). See [LICENSE](LICENSE) for details.
