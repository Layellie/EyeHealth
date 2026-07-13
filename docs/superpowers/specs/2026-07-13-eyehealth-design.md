# EyeHealth — Design Spec

**Date:** 2026-07-13
**Status:** Approved with user revisions (in-app guide, fullscreen sound option, first-run wizard, installer + portable)

## Purpose

A minimalist, modern, high-performance eye-health break reminder for Windows (20-20-20 style). Bilingual (Turkish/English). Distributed on GitHub as both an Inno Setup installer and a portable zip. Goal: surpass existing alternatives (Blink Eye, BreakTimer, Stretchly, EyeLeo, CareUEyes) on performance (native, ~30 MB RAM vs Electron's 150+ MB), fullscreen-handling flexibility, and real Turkish support.

## Stack

- **Qt 6.8 (Qt Quick / QML UI + C++20 core)**, CMake, MinGW (installed via `aqtinstall`; no Qt account needed).
- CLion-compatible project layout; builds with Qt's MinGW toolchain.

## Architecture

```
EyeHealth/
├── src/
│   ├── core/                    # UI-independent, unit-testable
│   │   ├── BreakScheduler       # State machine: Working → OnBreak → Working; Paused
│   │   └── AppSettings          # QSettings persistence
│   ├── platform/
│   │   ├── FullscreenDetector   # Abstract interface
│   │   └── win/WinFullscreenDetector  # Win32 impl
│   ├── ui/                      # QML bridge objects (Q_PROPERTY)
│   └── main.cpp
├── qml/                         # MainWindow, BreakOverlay, SettingsPage,
│   │                            # EyeHealthGuidePage, FirstRunWizard
├── i18n/                        # eyehealth_tr.ts, eyehealth_en.ts
├── resources/                   # Icons, chime sound (ding.wav), fonts
├── packaging/
│   ├── installer.iss            # Inno Setup script
│   └── make-portable.ps1        # windeployqt → portable zip
├── tests/                       # Qt Test unit tests for core/
└── CMakeLists.txt
```

## Components & Behavior

### BreakScheduler (core)
- States: `Working`, `OnBreak`, `Paused`, `BreakSuppressed` (fullscreen postpone).
- Single 1-second `QTimer`; runs in tray even when window closed. Idle CPU ~0%.
- Work duration presets: 10/20/30/45/60 min + custom. Break duration: 20 s / 1 min / 5 min + custom.
- Skip and postpone (+5 min) supported during/before breaks.
- On resume from system sleep / long idle: work timer restarts from zero.

### Main window (QML)
- Frameless, dark JetBrains-like theme (`#1e1f22` background, single accent color), circular countdown, duration pickers, pause/skip, settings gear.
- Closes to system tray (`QSystemTrayIcon`): tray menu shows remaining time, pause/resume, quit. If tray unavailable, stays a normal window.

### Break overlay
- On break start: semi-transparent full-screen dimmer on **every monitor**, soft fade-in.
- Shows countdown, "look 20 feet away" message, a random eye-exercise tip, Skip and Postpone (+5 min) buttons.

### Fullscreen detection & behavior
- Poll every 2 s: `GetForegroundWindow` + window-rect vs monitor-rect comparison + `QueryUserNotificationState`.
- When a fullscreen app (game, video, presentation) is foreground at break time, user-selected behavior applies:
  1. **Silent postpone** (default): break deferred until fullscreen ends.
  2. **Sound only**: play a short chime (ding) so the user knows it's break time; break itself is deferred (user can leave fullscreen to take it).
  3. **Show anyway**: overlay appears even over fullscreen apps.
- This preference is asked in the **first-run wizard** and changeable later in Settings.

### First-run wizard
- Shown once on first launch (works for both installer and portable installs; flag stored in QSettings).
- Steps: language (TR/EN, pre-selected from system locale) → work/break durations → fullscreen behavior (the 3 options above) → done.

### Eye health guide (in-app)
- Opened from Settings ("Eye Health Guide" / "Göz Sağlığı Rehberi").
- **In-app QML page** (not browser): scrollable, bilingual content — 20-20-20 rule, blinking, screen distance/brightness, dry-eye symptoms, when to see a doctor. Content lives in localized QML/resource text, switching with app language.

### Settings
- Work/break durations, language (instant switch via QTranslator retranslate, no restart), fullscreen behavior (3 options), chime sound on/off + volume, start with Windows (registry Run key), start minimized to tray.
- Persistence: `QSettings` (registry on Windows; INI fallback works for portable if configured — portable build uses INI file next to exe so it stays self-contained).

## i18n

- Qt Linguist `.ts` files for TR and EN; `lupdate`/`lrelease` wired into CMake.
- All user-facing strings wrapped in `qsTr()` / `tr()`.

## Packaging & GitHub

- `packaging/make-portable.ps1`: build → `windeployqt` → zip (settings stored in INI next to exe).
- `packaging/installer.iss`: Inno Setup — Start Menu shortcut, optional autostart, uninstaller.
- README in EN with TR section, MIT license, screenshots section, .gitignore, GitHub Actions optional (out of scope for v1).

## Error handling

- Tray unavailable → normal window mode.
- Multi-monitor changes during break → overlay windows recreated.
- Audio device missing → chime silently skipped.
- Sleep/resume → timer reset logic (see BreakScheduler).

## Testing

- Qt Test unit tests for `core/`: state transitions, postpone/skip, fullscreen suppression behavior (via mock FullscreenDetector), settings round-trip.
- Manual test checklist for overlay, tray, fullscreen detection with a real game/video.

## Out of scope (v1)

- Linux/macOS implementations (platform layer keeps the door open).
- Usage analytics/statistics, idle detection via input hooks, blue-light filter.
