<div align="center">

<img src="docs/screenshots/icon.png" width="96" alt="EyeHealth icon"/>

# EyeHealth

**A minimalist, native eye-care break reminder for Windows.**
Built with Qt 6 (C++/QML) — fast, tiny, and out of your way.

[![Qt](https://img.shields.io/badge/Qt-6.8-41CD52?logo=qt&logoColor=white)](https://www.qt.io)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org)
[![Platform](https://img.shields.io/badge/platform-Windows-0078D4?logo=windows&logoColor=white)](#install)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![i18n](https://img.shields.io/badge/languages-English%20%C2%B7%20T%C3%BCrk%C3%A7e-orange)](#features)

*Your eyes blink 66% less in front of a screen. EyeHealth brings the [20-20-20 rule](#why-20-20-20) to your desktop — without getting in your way.*

**English · [Türkçe](#türkçe)**

<img src="docs/screenshots/home-en.png" width="340" alt="EyeHealth main window"/>

</div>

---

## Why EyeHealth?

Most break reminders are Electron apps that idle at 150+ MB of RAM, and almost none of them handle the moment that actually matters: **you're in a game, a movie, or a presentation** when the break hits. EyeHealth is different:

|  | **EyeHealth** | Typical Electron break apps |
|---|---|---|
| Memory footprint | **~30 MB, native C++** | 150–300 MB |
| Fullscreen handling | **3 modes, your choice** | usually none or on/off |
| Turkish + English | **Yes, live switch** | rarely |
| Portable version | **Yes** | rarely |
| Break overlay | Every monitor, smooth fade | varies |

## Features

- ⏱ **Work & break durations you control** — presets (10–60 min work, 20 s–5 min break) or any custom value
- 🖥 **Fullscreen awareness** — when a game, movie or presentation is on screen, *you* decide what happens:
  - *Postpone silently* — the break waits until you leave fullscreen
  - *Soft chime only* — a gentle "ding" tells you it's time, nothing interrupts you
  - *Show anyway* — the break overlay appears even over fullscreen apps
- 🌒 **Full-screen break overlay** on every monitor with countdown, eye-exercise tips, *Skip* and *+5 min*
- 🧙 **First-run wizard** — language, durations and fullscreen behavior set up in three quick steps
- 👁 **Built-in eye health guide** — screen distance, lighting, blink habits, warning signs
- 🔔 **System tray** — close to tray, pause/resume, remaining time at a glance
- 🚀 **Start with Windows** (optional) and start-minimized mode
- 🌍 **English & Turkish** — switches live, no restart
- 😴 **Sleep-aware** — the timer resets sensibly after your PC wakes up
- ⚡ **Native performance** — one 1-second timer, ~0% idle CPU, no Electron

## Screenshots

| Break overlay (every monitor) |
|:---:|
| <img src="docs/screenshots/break-overlay.png" width="720" alt="Break overlay"/> |

| Home | Settings | Eye health guide | First-run wizard |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/home-tr.png" width="200"/> | <img src="docs/screenshots/settings.png" width="200"/> | <img src="docs/screenshots/guide.png" width="200"/> | <img src="docs/screenshots/wizard-en.png" width="200"/> |

## Install

- **Installer** — download `EyeHealth-Setup-x.y.z.exe` from [Releases](../../releases), run it, done. Includes optional "start with Windows" and a clean uninstaller.
- **Portable** — download `EyeHealth-portable.zip`, unzip anywhere (even a USB stick), run `EyeHealth.exe`. Settings live next to the exe in `EyeHealth.ini`; nothing touches the registry.

## Why 20-20-20?

Every **20 minutes**, look at something **20 feet** (~6 m) away for **20 seconds**. This relaxes the ciliary muscle that focuses your eye and is the single most recommended habit against digital eye strain (computer vision syndrome). EyeHealth automates the rhythm and its built-in guide covers the rest — blinking, screen distance, lighting, and when to see a doctor.

## Build from source

Requirements: **Qt 6.8 (mingw_64)** + **MinGW 13.1** — easiest via [aqtinstall](https://github.com/miurahr/aqtinstall):

```powershell
pip install aqtinstall
aqt install-qt windows desktop 6.8.3 win64_mingw -O C:\Qt
aqt install-tool windows desktop tools_mingw1310 -O C:\Qt

cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64 -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build
ctest --test-dir build          # run the unit tests
```

> Opening in **CLion**: the project ships a `CMakePresets.json`, and `CMakeLists.txt` auto-detects a Qt install at `C:\Qt\6.8.3\mingw_64` if `CMAKE_PREFIX_PATH` isn't set — it builds out of the box.

Packaging (portable zip + installer when Inno Setup 6 is installed):

```powershell
powershell -ExecutionPolicy Bypass packaging\make-portable.ps1
```

## Architecture

```
src/core/       BreakScheduler (state machine) + AppSettings — UI-independent, unit tested
src/platform/   FullscreenDetector interface + Win32 implementation (SHQueryUserNotificationState + window rect)
src/ui/         AppController — thin QML bridge (tray, chime, autostart, live language switching)
qml/            Qt Quick UI — home, break overlay, settings, guide, first-run wizard, themed components
i18n/           Qt Linguist catalogs (tr) + tools/fill_tr.py translation table
packaging/      make-portable.ps1 + Inno Setup script
```

The scheduler is a pure state machine (`Working → OnBreak / Suppressed → Working`, plus `Paused`) with injectable clock and fullscreen probe — every transition is covered by Qt Test unit tests, including fullscreen policies and sleep detection.

### Updating translations

```powershell
lupdate qml src -ts i18n\eyehealth_tr.ts -source-language en -target-language tr
python tools\fill_tr.py     # add new strings to the table first — exits non-zero if anything is untranslated
lrelease i18n\eyehealth_tr.ts -qm i18n\eyehealth_tr.qm
```

## Roadmap

- [ ] Linux support (the platform layer is already abstracted)
- [ ] Idle detection (skip breaks when you're away)
- [ ] Usage statistics

---

<div align="center">

## Türkçe

</div>

**Windows için sade ve yerel (native) bir göz sağlığı mola hatırlatıcısı.** Qt 6 (C++/QML) ile geliştirilmiştir; hızlıdır, hafiftir ve çalışmanızı bölmez. 20-20-20 kuralını uygular: her 20 dakikada bir, yaklaşık 6 metre uzaktaki bir noktaya en az 20 saniye bakılması önerilir.

### Neden EyeHealth?

Yaygın mola hatırlatıcılarının çoğu, boşta bile 150 MB'tan fazla RAM tüketen Electron tabanlı uygulamalardır. Üstelik neredeyse hiçbiri en kritik durumu yönetmez: mola vakti geldiğinde **oyun oynuyor, film izliyor ya da sunum yapıyor** olabilirsiniz. EyeHealth yaklaşık 30 MB RAM ile çalışır ve tam ekran bir uygulama algıladığında kararı size bırakır: **molayı sessizce erteler**, **yalnızca kısa bir bildirim sesi çalar** (böylece mola sizi beklerken vaktin geldiğini duyarsınız) ya da **molayı yine de gösterir**.

### Özellikler

- ⏱ Özelleştirilebilir çalışma süresi (10–60 dk veya özel değer) ve mola süresi (20 sn – 5 dk veya özel değer)
- 🖥 Tam ekran algılama; üç farklı davranış seçeneği ilk açılış sihirbazında sorulur
- 🌒 Tüm monitörlerde yumuşak geçişli mola perdesi: geri sayım, göz egzersizi önerileri, *Molayı atla* ve *+5 dakika* seçenekleri
- 👁 Uygulama içi Göz Sağlığı Rehberi: ekran mesafesi, aydınlatma, göz kırpma alışkanlığı ve doktora başvurulması gereken durumlar
- 🔔 Sistem tepsisi desteği, Windows ile birlikte başlatma, simge durumunda başlatma
- 🌍 Türkçe ve İngilizce arayüz; dil, uygulamayı yeniden başlatmaya gerek kalmadan anında değiştirilebilir
- 😴 Bilgisayar uyku modundan uyandığında sayaç akıllıca sıfırlanır
- ⚡ Yerel C++: boşta yaklaşık %0 işlemci kullanımı, Electron yok

### Kurulum

- **Kurulum paketi:** [Releases](../../releases) sayfasından `EyeHealth-Setup-x.y.z.exe` dosyasını indirip çalıştırmanız yeterlidir. Türkçe kurulum arayüzü, isteğe bağlı "Windows ile başlat" seçeneği ve temiz bir kaldırıcı içerir.
- **Taşınabilir sürüm:** `EyeHealth-portable.zip` dosyasını dilediğiniz klasöre (USB bellek dâhil) çıkarıp `EyeHealth.exe` dosyasını çalıştırın. Ayarlar, programın yanındaki `EyeHealth.ini` dosyasında saklanır; kayıt defterine hiçbir şey yazılmaz.

### Kaynak koddan derleme

Yukarıdaki [Build from source](#build-from-source) bölümündeki adımlar aynen geçerlidir (Qt 6.8 + MinGW 13.1). Proje, CLion ile açıldığında ek bir ayar gerektirmeden derlenir.

---

<div align="center">

**⭐ Gözlerinize iyi bakın — if EyeHealth helps you, a star helps others find it.**

[MIT License](LICENSE) · Built with Qt 6 · No telemetry, no network calls, no nonsense

</div>
