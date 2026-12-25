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

<img src="docs/screenshots/home.png" width="300" alt="EyeHealth main window"/>

</div>

---

EyeHealth runs in the Windows system tray and reminds you to follow the [20-20-20 rule](#why-20-20-20). When a game, movie, or presentation is fullscreen, or when an app you excluded is in focus, it can wait silently, play a short chime, or still show the overlay.

While sitting idle in the tray, EyeHealth unloads the QML engine and holds around 1–3 MB working set with 0% CPU. Private memory is about 6 MB when it was started in the tray and about 38 MB once the window has been opened and closed. The installer is 13.5 MB and the portable archive is 16.8 MB. No telemetry. EyeHealth never goes online unless you turn on the update check, which asks GitHub for the latest version number once a day.

## What it does

- Compact 300x408 panel, plus an always-on-top mini counter (186x42) that hides itself while a fullscreen app is active.
- Nine themes, three of them for OLED screens: OLED Black (pure `#000000`), OLED White, and Full OLED, which also draws controls as outlines so as few pixels as possible light up.
- Themes can follow the light or dark mode of Windows or switch by the clock, and any accent color can replace the one of the theme.
- Burn-in protection for OLED: the mini counter and the break screen shift by a few pixels from time to time.
- Profiles (General, Code, Game, Reading) with their own work and break lengths, switchable from the panel and the tray menu.
- Work intervals up to 240 minutes and break lengths up to 30 minutes. Step through common values or click the number and type your own. Changing the work length keeps the time you have already worked.
- Optional long break after a chosen number of completed short breaks.
- Optional animated eye exercises during breaks: follow the dot, near and far focus, slow blinking.
- Optional blink and water reminders: a small card in the corner that closes by itself and never takes the focus.
- Optional working hours: choose the days and times, outside of them nothing counts down.
- Pause for 30 minutes, 1 hour, or until tomorrow (06:00). Breaks come back on their own, also after a restart.
- Global shortcuts: `Ctrl+Alt+Shift+B` starts a break, `Ctrl+Alt+Shift+P` pauses or resumes. They can be turned off in settings.
- Fullscreen detection using Windows shell state and `DwmGetWindowAttribute` bounds, ignoring normal maximized windows even when the taskbar hides automatically.
- Process exclusion list in settings so apps like `zoom.exe`, `teams.exe`, or `obs64.exe` postpone breaks even in windowed mode.
- Optional call detection: breaks wait silently while any app uses the microphone or camera. It only reads the usage list Windows keeps for its privacy settings.
- Break notice 15 seconds before the overlay appears, shown in the bottom right corner without stealing focus, with `+5 minutes` and `Break now` actions.
- Break overlay across every connected monitor with countdown, eye exercise tips, `Esc` to skip, `P` to postpone by 5 minutes, and an optional strict mode that hides skip controls.
- Idle, lock, and sleep handling: resets the countdown after 3 minutes away from keyboard and mouse (`GetLastInputInfo`), when the PC wakes from sleep, or after unlocking the screen.
- Breaks finished today, a chart of the last 7 days, and your daily streak. Everything stays on your PC.
- Your own WAV file as the break sound.
- Native Win32 system tray icon that shows the remaining minutes, a menu with break, pause and profile actions, single instance guard, optional start with Windows, start minimized mode, and live English / Turkish switching.
- Short eye health guide covering screen distance, room lighting, blinking, and when to see an eye doctor.

## Screenshots

| Break overlay (every monitor) |
|:---:|
| <img src="docs/screenshots/break-overlay.png" width="720" alt="Break overlay"/> |

| Themes |
|:---:|
| <img src="docs/screenshots/themes.png" width="720" alt="The panel in all nine themes"/> |

| Mini mode |
|:---:|
| <img src="docs/screenshots/mini.png" width="186" alt="Always-on-top mini counter"/> |

| Home | Settings | Eye health guide | Setup wizard |
|:---:|:---:|:---:|:---:|
| <img src="docs/screenshots/home.png" width="200" alt="EyeHealth home screen"/> | <img src="docs/screenshots/settings.png" width="200" alt="EyeHealth settings screen"/> | <img src="docs/screenshots/guide.png" width="200" alt="EyeHealth guide screen"/> | <img src="docs/screenshots/wizard.png" width="200" alt="EyeHealth setup wizard"/> |

## Install

Download either build from [Releases](../../releases):

- Installer (`EyeHealth-Setup-1.2.0.exe`): installs per user, includes Turkish and English setup UI, optional Windows startup, and an uninstaller.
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
src/core/       BreakScheduler state machine, AppSettings, working hours and reminder counters (QtCore only, unit tested)
src/platform/   FullscreenDetector interface, WinFullscreenDetector (DWM + process list), WinTrayIcon (Shell_NotifyIconW + WTS/power/idle), WinMeetingDetector (mic/camera usage), WinUpdateChecker (WinHTTP)
src/ui/         AppController QML singleton (lazy QQmlApplicationEngine, chime, autostart, live i18n)
qml/            Theme palettes and Qt Quick views (Main, HomeView, MiniWindow, BreakOverlay, PreBreakToast, ReminderToast, SettingsView + settings/ pages, GuideView, FirstRunWizard)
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

Tepside beklerken QML motoru bellekten boşaltılır; boşta CPU kullanımı %0, working set yaklaşık 1–3 MB civarında kalır. Private bellek, uygulama tepside başlatıldıysa yaklaşık 6 MB, pencere bir kez açılıp kapatıldıysa yaklaşık 38 MB'tır. Kurulum dosyası 13.5 MB, taşınabilir arşiv 16.8 MB. Telemetri yok. Güncelleme denetimini açmadığın sürece internete hiç bağlanmaz; açarsan günde bir kez GitHub'dan son sürüm numarasını sorar.

### Neler yapıyor?

- 300x408 boyutunda compact panel ve hep üstte duran 186x42 mini sayaç. Mini sayaç tam ekran uygulama açıkken kendini gizler.
- Üçü OLED ekranlar için olmak üzere dokuz tema: OLED Siyah (tam `#000000`), OLED Beyaz ve kontrolleri yalnızca çerçeve olarak çizip en az pikseli yakan Full OLED.
- Tema, Windows'un açık/koyu modunu izleyebilir veya saate göre değişebilir. Temanın vurgu rengi yerine istediğin rengi seçebilirsin.
- OLED yanma koruması: mini sayaç ve mola ekranı arada bir birkaç piksel kayar.
- Kendi çalışma ve mola süreleri olan profiller (Genel, Kod, Oyun, Okuma). Panelden veya tepsi menüsünden değiştirilir.
- Çalışma süresi 240 dakikaya, mola süresi 30 dakikaya kadar ayarlanır. Hazır değerler arasında gezebilir ya da sayıya tıklayıp kendi değerini yazabilirsin. Çalışma süresini değiştirince o ana kadar çalıştığın süre korunur.
- İstersen belirlediğin sayıda kısa moladan sonra bir uzun mola gelir.
- İsteğe bağlı animasyonlu göz egzersizleri: noktayı takip etme, yakın-uzak odak, yavaş göz kırpma.
- İsteğe bağlı göz kırpma ve su hatırlatıcısı: köşede beliren, odak çalmayan ve kendiliğinden kapanan küçük bir kart.
- İsteğe bağlı çalışma saatleri: seçtiğin gün ve saatlerin dışında sayaç işlemez.
- 30 dakika, 1 saat veya yarına kadar (06:00) duraklatabilirsin. Süre dolunca molalar kendiliğinden devam eder, uygulama yeniden başlasa bile.
- Global kısayollar: `Ctrl+Alt+Shift+B` mola başlatır, `Ctrl+Alt+Shift+P` duraklatır veya devam ettirir. Ayarlardan kapatılabilir.
- Tam ekran algılama Windows bildirim durumu ve `DwmGetWindowAttribute` sınırlarıyla çalışır; görev çubuğu otomatik gizlenirken bile normal ekranı kaplamış pencereleri tam ekran sanmaz.
- Ayarlardaki uygulama istisna listesine `zoom.exe`, `teams.exe`, `obs64.exe` gibi programları yazarak pencere modundayken bile molayı erteleyebilirsin.
- İsteğe bağlı görüşme algılama: bir uygulama mikrofonu veya kamerayı kullanırken mola sessizce bekler. Yalnızca Windows'un gizlilik ayarları için tuttuğu kullanım listesine bakar.
- Moladan 15 saniye önce sağ alt köşede odak çalmayan küçük bir uyarı çıkar; buradan 5 dakika erteleyebilir veya molayı hemen başlatabilirsin.
- Mola ekranı bağlı tüm monitörlerde açılır. `Esc` ile atlayabilir, `P` ile 5 dakika erteleyebilir ya da katı modu açarak mola bitene kadar atlamayı kapatabilirsin.
- Bilgisayar uykudan uyandığında, ekran kilidi açıldığında veya 3 dakika klavye/fare kullanmadığında sayaç otomatik sıfırlanır.
- Ana ekranda bugünkü mola sayın, son 7 günün grafiği ve günlük serin görünür. Veriler yalnızca bilgisayarında kalır.
- Mola sesi olarak kendi WAV dosyanı seçebilirsin.
- Kalan dakikayı gösteren tepsi ikonu; mola, duraklatma ve profil seçenekli tepsi menüsü, tek kopya koruması, isteğe bağlı Windows ile başlatma, tepsiye küçültülmüş açılış ve yeniden başlatmadan Türkçe / İngilizce dil değişimi bulunur.
- Uygulama içi rehberde ekran mesafesi, aydınlatma, göz kırpma ve doktora ne zaman başvurulması gerektiği özetlenir.

### Kurulum

[Releases](../../releases) sayfasından istediğin paketi indirebilirsin:

- Kurulum paketi (`EyeHealth-Setup-1.2.0.exe`): kullanıcı bazlı kurulur, Türkçe kurulum ekranı ve kaldırıcı içerir.
- Taşınabilir sürüm (`EyeHealth-portable.zip`): istediğin klasöre (USB bellek dahil) açıp `EyeHealth.exe` dosyasını çalıştırabilirsin. Ayarlar yanındaki `EyeHealth.ini` dosyasına yazılır, kayıt defterine dokunulmaz.

### Kaynak koddan derleme

Yukarıdaki [Build from source](#build-from-source) bölümündeki komutlar aynen geçerli (Qt 6.8 + MinGW 13.1). CLion ile açıldığında ek ayar istemeden derlenir.

---

<div align="center">

[MIT License](LICENSE) · Made by Samet Kaşmer · [layellie.dev](https://layellie.dev)

</div>
