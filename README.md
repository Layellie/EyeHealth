<div align="center">

<img src="docs/banner.png" alt="EyeHealth, a native 20-20-20 break reminder for Windows built with Qt 6"/>

# EyeHealth

**A native Windows break reminder built with Qt 6 and C++20.**

[![Qt](https://img.shields.io/badge/Qt-6.8-41CD52?logo=qt&logoColor=white)](https://www.qt.io)
[![C++](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org)
[![Platform](https://img.shields.io/badge/platform-Windows-0078D4?logo=windows&logoColor=white)](#install)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)
[![i18n](https://img.shields.io/badge/languages-English%20%C2%B7%20T%C3%BCrk%C3%A7e-orange)](#what-it-does)

**English · [Türkçe](#türkçe)**

<img src="docs/screenshots/home.png" width="340" alt="EyeHealth main window"/>

</div>

---

EyeHealth runs in the Windows system tray and reminds you to follow the [20-20-20 rule](#why-20-20-20). When a game, movie, or presentation is fullscreen, or when an app you excluded is in focus, it can wait silently, play a short chime, or still show the overlay.

While sitting idle in the tray, EyeHealth unloads the QML engine and holds around 1 MB working set (6 MB private RAM) with 0% CPU. The installer is 13.3 MB and the portable archive is 16.6 MB. No telemetry and no network calls.

## What it does

- Custom work intervals (10 to 60 minutes, or any value up to 240 minutes) and break lengths (20 seconds to 5 minutes, or up to 30 minutes).
- Fullscreen detection using Windows shell state and `DwmGetWindowAttribute` bounds, ignoring normal maximized windows even when the taskbar hides automatically.
- Process exclusion list in settings so apps like `zoom.exe`, `teams.exe`, or `obs64.exe` postpone breaks even in windowed mode.
- Break notice 15 seconds before the overlay appears, shown in the bottom right corner without stealing focus, with `+5 minutes` and `Break now` actions.
- Break overlay across every connected monitor with countdown, eye exercise tips, `Esc` to skip, `P` to postpone by 5 minutes, and an optional strict mode that hides skip controls.
- Idle, lock, and sleep handling: resets the countdown after 3 minutes away from keyboard and mouse (`GetLastInputInfo`), when the PC wakes from sleep, or after unlocking the screen.
- Local daily counter on the home screen showing how many breaks you finished today, reset at midnight.
- Native Win32 system tray icon and menu, single instance guard, optional start with Windows, start minimized mode, and live English / Turkish switching.
- Short eye health guide covering screen distance, room lighting, blinking, and when to see an eye doctor.

## Screenshots

| Break overlay (every monitor) |
|:---:|
| <img src="docs/screenshots/break-overlay.png" width="720" alt="Break overlay"/> |

| Home | Settings | Eye health guide | Setup wizard |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/home.png" width="200" alt="EyeHealth home screen"/> | <img src="docs/screenshots/settings.png" width="200" alt="EyeHealth settings screen"/> | <img src="docs/screenshots/guide.png" width="200" alt="EyeHealth guide screen"/> | <img src="docs/screenshots/wizard.png" width="200" alt="EyeHealth setup wizard"/> |

## Install

Download either build from [Releases](../../releases):

- Installer (`EyeHealth-Setup-1.1.0.exe`): installs per user, includes Turkish and English setup UI, optional Windows startup, and an uninstaller.
- Portable (`EyeHealth-portable.zip`): unzip anywhere, including a USB drive, and run `EyeHealth.exe`. Settings stay next to the executable in `EyeHealth.ini` and nothing writes to the registry.

## Why 20-20-20?

Every 20 minutes, look at something roughly 20 feet (6 meters) away for at least 20 seconds. Ophthalmologists commonly recommend this habit to reduce digital eye strain, though EyeHealth is a reminder tool and not medical software.

## Build from source

Requirements: Qt 6.8 (`mingw_64`), MinGW 13.1, CMake, and Ninja. You can install Qt with [aqtinstall](https://github.com/miurahr/aqtinstall):

```powershell
pip install aqtinstall
aqt install-qt windows desktop 6.8.3 win64_mingw -O C:\Qt
aqt install-tool windows desktop tools_mingw1310 -O C:\Qt

cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64 -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target EyeHealth_qmllint
```

CLion users can open the repo directly: `CMakePresets.json` is included and `CMakeLists.txt` checks `C:\Qt\6.8.3\mingw_64` automatically when `CMAKE_PREFIX_PATH` is unset.

To produce the portable zip and Inno Setup installer locally:

```powershell
powershell -ExecutionPolicy Bypass packaging\make-portable.ps1
```

## Architecture

```
src/core/       BreakScheduler state machine + AppSettings (QtCore only, unit tested)
src/platform/   FullscreenDetector interface, WinFullscreenDetector (DWM + process list), WinTrayIcon (Shell_NotifyIconW + WTS/power/idle)
src/ui/         AppController QML singleton (lazy QQmlApplicationEngine, chime, autostart, live i18n)
qml/            Qt Quick views (Main, HomeView, BreakOverlay, PreBreakToast, SettingsView, GuideView, FirstRunWizard)
i18n/           Qt Linguist catalog (eyehealth_tr.ts, compiled to .qm automatically via qt_add_translations)
packaging/      make-portable.ps1 + Inno Setup script
```

`BreakScheduler` has no UI dependency. Clock, fullscreen checks, and idle time are injected, so unit tests cover countdowns, sleep gaps, session locks, AFK resets, fullscreen policies, and break warnings without real wall clock waits.

### Updating translations

```powershell
lupdate qml src -ts i18n\eyehealth_tr.ts -source-language en -target-language tr
python tools\fill_tr.py
```

CMake compiles `i18n/eyehealth_tr.ts` into the binary automatically during the build.

## Still open

- Linux support. The platform detector and tray sit behind narrow Windows files, so porting them is straightforward, though I have not started it yet.

---

<div align="center">

## Türkçe

</div>

EyeHealth, Windows sistem tepsisinde çalışan ve 20-20-20 kuralını hatırlatan yerel bir masaüstü uygulaması. Qt 6 ve C++20 ile yazıldı. Oyun, film veya sunum gibi tam ekran bir pencere açıkken ya da hariç tuttuğun bir uygulamada çalışırken molayı sessizce erteleyebilir, sadece kısa bir bildirim sesi çalabilir ya da ekranı yine de gösterebilirsin.

Tepside beklerken QML motoru bellekten boşaltılır; boşta CPU kullanımı %0, bellek kullanımı yaklaşık 1 MB working set (6 MB private RAM) civarında kalır. Kurulum dosyası 13.3 MB, taşınabilir arşiv 16.6 MB. Telemetri veya ağ isteği yok.

### Neler yapıyor?

- Çalışma süresini (10 ile 60 dk arası hazır seçenekler veya 240 dk'ya kadar özel değer) ve mola süresini (20 sn ile 5 dk arası veya 30 dk'ya kadar) ayarlayabilirsin.
- Tam ekran algılama Windows bildirim durumu ve `DwmGetWindowAttribute` sınırlarıyla çalışır; görev çubuğu otomatik gizlenirken bile normal ekranı kaplamış pencereleri tam ekran sanmaz.
- Ayarlardaki uygulama istisna listesine `zoom.exe`, `teams.exe`, `obs64.exe` gibi programları yazarak pencere modundayken bile molayı erteleyebilirsin.
- Moladan 15 saniye önce sağ alt köşede odak çalmayan küçük bir uyarı çıkar; buradan 5 dakika erteleyebilir veya molayı hemen başlatabilirsin.
- Mola ekranı bağlı tüm monitörlerde açılır. `Esc` ile atlayabilir, `P` ile 5 dakika erteleyebilir ya da katı modu açarak mola bitene kadar atlamayı kapatabilirsin.
- Bilgisayar uykudan uyandığında, ekran kilidi açıldığında veya 3 dakika klavye/fare kullanmadığında sayaç otomatik sıfırlanır.
- Ana ekranda o gün tamamladığın mola sayısı yerel olarak tutulur ve gece yarısı sıfırlanır.
- Win32 sistem tepsisi menüsü, tek kopya koruması, isteğe bağlı Windows ile başlatma, tepsiye küçültülmüş açılış ve yeniden başlatmadan Türkçe / İngilizce dil değişimi bulunur.
- Uygulama içi rehberde ekran mesafesi, aydınlatma, göz kırpma ve doktora ne zaman başvurulması gerektiği özetlenir.

### Kurulum

[Releases](../../releases) sayfasından istediğin paketi indirebilirsin:

- Kurulum paketi (`EyeHealth-Setup-1.1.0.exe`): kullanıcı bazlı kurulur, Türkçe kurulum ekranı ve kaldırıcı içerir.
- Taşınabilir sürüm (`EyeHealth-portable.zip`): istediğin klasöre (USB bellek dahil) açıp `EyeHealth.exe` dosyasını çalıştırabilirsin. Ayarlar yanındaki `EyeHealth.ini` dosyasına yazılır, kayıt defterine dokunulmaz.

### Kaynak koddan derleme

Yukarıdaki [Build from source](#build-from-source) bölümündeki komutlar aynen geçerli (Qt 6.8 + MinGW 13.1). CLion ile açıldığında ek ayar istemeden derlenir.

---

<div align="center">

[MIT License](LICENSE) · Made by Samet Kaşmer · [layellie.dev](https://layellie.dev)

</div>
