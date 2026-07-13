# EyeHealth 👁

A minimalist, native eye-care break reminder for Windows. Built with Qt 6 (C++/QML) — fast, tiny, and out of your way. Follows the 20-20-20 rule with a JetBrains-inspired dark UI.

**English · [Türkçe aşağıda ↓](#türkçe)**

## Features

- ⏱ **Custom work & break durations** — presets or any custom value
- 🖥 **Fullscreen awareness** — when you're gaming, watching or presenting, choose: postpone silently, play a soft chime only, or show the break anyway
- 🌒 **Full-screen break overlay** on every monitor, with skip and +5 min
- 🔔 System tray, autostart with Windows, start minimized
- 🌍 English & Turkish, switchable live — no restart
- 👁 Built-in eye health guide
- ⚡ Native C++ — low RAM, no Electron

## Install

- **Installer:** grab `EyeHealth-Setup-x.y.z.exe` from [Releases](../../releases)
- **Portable:** grab `EyeHealth-portable.zip`, unzip anywhere, run `EyeHealth.exe` (settings stay in the folder as `EyeHealth.ini`)

## Build from source

Requirements: Qt 6.8 (mingw_64) + MinGW 13.1 — easiest via [aqtinstall](https://github.com/miurahr/aqtinstall):

```powershell
pip install aqtinstall
aqt install-qt windows desktop 6.8.3 win64_mingw -O C:\Qt
aqt install-tool windows desktop tools_mingw1310 -O C:\Qt

cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64 -DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build
ctest --test-dir build
```

Packaging (portable zip + installer if Inno Setup is present):

```powershell
powershell -ExecutionPolicy Bypass packaging\make-portable.ps1
```

### Updating translations

```powershell
lupdate qml src -ts i18n\eyehealth_tr.ts -source-language en -target-language tr
python tools\fill_tr.py     # add new strings to the table first
lrelease i18n\eyehealth_tr.ts -qm i18n\eyehealth_tr.qm
```

## Architecture

```
src/core/       BreakScheduler (state machine) + AppSettings — UI-independent, unit tested
src/platform/   FullscreenDetector interface + Win32 implementation
src/ui/         AppController — thin QML bridge (tray, chime, autostart, language)
qml/            Qt Quick UI: home, break overlay, settings, guide, first-run wizard
```

---

## Türkçe

Windows için minimalist, yerel (native) göz sağlığı mola hatırlatıcısı. Qt 6 (C++/QML) ile yazıldı — hızlı, küçük ve işinize karışmaz. 20-20-20 kuralını uygular, JetBrains esintili koyu arayüze sahiptir.

### Özellikler

- ⏱ **Özelleştirilebilir çalışma ve mola süreleri** — hazır seçenekler veya özel değer
- 🖥 **Tam ekran algılama** — oyun, film veya sunumdayken: sessizce ertele, sadece kısa bir bildirim sesi çal ya da molayı yine de göster
- 🌒 Tüm monitörlerde tam ekran mola perdesi; atla ve +5 dk seçenekleri
- 🔔 Sistem tepsisi, Windows ile başlatma, küçültülmüş başlatma
- 🌍 Türkçe ve İngilizce — yeniden başlatmadan anında değişir
- 👁 Uygulama içi göz sağlığı rehberi
- ⚡ Yerel C++ — düşük RAM, Electron yok

### Kurulum

- **Kurulum paketi:** [Releases](../../releases) sayfasından `EyeHealth-Setup-x.y.z.exe`
- **Taşınabilir:** `EyeHealth-portable.zip` — istediğiniz yere açın, `EyeHealth.exe` çalıştırın (ayarlar klasördeki `EyeHealth.ini` dosyasında kalır)

### Kaynaktan derleme

Yukarıdaki İngilizce bölümdeki adımlar geçerlidir (Qt 6.8 + MinGW 13.1, CMake + Ninja).

## License

[MIT](LICENSE)
