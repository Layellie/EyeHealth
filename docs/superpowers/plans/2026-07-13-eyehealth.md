# EyeHealth Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Native Windows eye-health break reminder (20-20-20) with TR/EN UI, fullscreen detection (3 behaviors), first-run wizard, in-app health guide, tray, installer + portable packaging.

**Architecture:** C++20 core (state machine + settings) compiled as a static lib shared with Qt Test unit tests; thin `AppController` bridge exposes friendly properties to a QML (Qt Quick) dark-themed UI; Win32 platform layer behind an abstract interface. Spec: `docs/superpowers/specs/2026-07-13-eyehealth-design.md`.

**Tech Stack:** Qt 6.8.3 (mingw_64 via aqtinstall), MinGW 13.1 (`C:\Qt\Tools\mingw1310_64`), CMake+Ninja from CLion bundle, Qt Test, Inno Setup (optional), Python 3.12 for asset/i18n scripts.

## Global Constraints

- Qt version: 6.8.3, `CMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64`, compiler `C:/Qt/Tools/mingw1310_64/bin/g++.exe`.
- CMake/Ninja: `$env:LOCALAPPDATA\Programs\CLion\bin\cmake\win\x64\bin\cmake.exe`, `...\bin\ninja\win\x64\ninja.exe`.
- Python: `$env:LOCALAPPDATA\Programs\Python\Python312\python.exe` (the `python` alias is a broken Store shim — always use the full path).
- C++20, `QT_NO_CAST_FROM_ASCII` not enforced; source language of all UI strings is **English** (Turkish lives in `i18n/eyehealth_tr.ts`).
- Theme constants (exact): bg `#1e1f22`, surface `#2b2d30`, surfaceHover `#35373b`, border `#393b40`, text `#dfe1e5`, textDim `#9da0a8`, accent `#3574f0`, accentHover `#4c84f2`, danger `#db5c5c`, radius 8, font "Segoe UI".
- Defaults: work 20 min, break 20 s, fullscreen behavior Postpone(0), chime on, postpone step 300 s.
- Fullscreen behaviors: `0=Postpone (silent)`, `1=SoundOnly (chime, break deferred)`, `2=ShowAnyway`.
- Every commit message follows `type: summary` (feat/test/chore/docs) and ends with the Claude co-author trailer.
- Build helper used by all tasks (define once per shell session):

```powershell
$cm    = "$env:LOCALAPPDATA\Programs\CLion\bin\cmake\win\x64\bin\cmake.exe"
$ninja = "$env:LOCALAPPDATA\Programs\CLion\bin\ninja\win\x64\bin\ninja.exe"  # NOTE: verify exact path in Task 1
$py    = "$env:LOCALAPPDATA\Programs\Python\Python312\python.exe"
$qt    = "C:/Qt/6.8.3/mingw_64"
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.8.3\mingw_64\bin;$env:PATH"
function Build { & $cm --build build }
function Configure { & $cm -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug "-DCMAKE_PREFIX_PATH=$qt" "-DCMAKE_MAKE_PROGRAM=$ninja" "-DCMAKE_CXX_COMPILER=C:/Qt/Tools/mingw1310_64/bin/g++.exe" }
```

---

### Task 1: Environment verification

**Files:** none (environment only)

**Interfaces:**
- Produces: working `C:\Qt\6.8.3\mingw_64` (qmake, windeployqt, lupdate, lrelease) and `C:\Qt\Tools\mingw1310_64\bin\g++.exe`; verified cmake/ninja paths.

- [ ] **Step 1: Wait for the background aqtinstall job to finish** (started before planning; marker line `QT-INSTALL-DONE`).

- [ ] **Step 2: Verify toolchain**

Run:
```powershell
C:\Qt\6.8.3\mingw_64\bin\qmake.exe -v
C:\Qt\Tools\mingw1310_64\bin\g++.exe --version
Test-Path C:\Qt\6.8.3\mingw_64\bin\windeployqt.exe, C:\Qt\6.8.3\mingw_64\bin\lupdate.exe, C:\Qt\6.8.3\mingw_64\bin\lrelease.exe
Get-ChildItem "$env:LOCALAPPDATA\Programs\CLion\bin\ninja" -Recurse -Filter ninja.exe | Select-Object -First 1 -ExpandProperty FullName
```
Expected: Qt 6.8.3 reported, g++ 13.x, three `True`, one ninja path (record it).

- [ ] **Step 3: If any component missing**, re-run the failed `aqt` command in the foreground and re-verify.

---

### Task 2: Project skeleton + smoke build

**Files:**
- Create: `CMakeLists.txt` (replace), `src/main.cpp`, `qml/Main.qml`, `.gitignore`, `CMakePresets.json`
- Delete: `main.cpp` (root)

**Interfaces:**
- Produces: `EyeHealth.exe` target; QML module URI `EyeHealth`; `--selftest` CLI flag (app exits 0 after 1.5 s) used by all later smoke tests.

- [ ] **Step 1: Write `.gitignore`**

```gitignore
cmake-build-*/
build*/
dist/
.idea/
*.user
```

- [ ] **Step 2: Replace root `CMakeLists.txt`**

```cmake
cmake_minimum_required(VERSION 3.21)
project(EyeHealth VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Widgets Svg Test)
qt_standard_project_setup(REQUIRES 6.8)

# ---- core static lib (shared with tests) ----
qt_add_library(eyehealth_core STATIC
    src/core/AppSettings.cpp src/core/AppSettings.h
    src/core/BreakScheduler.cpp src/core/BreakScheduler.h
)
target_include_directories(eyehealth_core PUBLIC src)
target_link_libraries(eyehealth_core PUBLIC Qt6::Core)

# ---- app ----
qt_add_executable(EyeHealth WIN32
    src/main.cpp
    src/platform/FullscreenDetector.h
    src/platform/win/WinFullscreenDetector.cpp src/platform/win/WinFullscreenDetector.h
    src/ui/AppController.cpp src/ui/AppController.h
)
target_link_libraries(EyeHealth PRIVATE eyehealth_core
    Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Widgets Qt6::Svg
    user32 shell32 winmm)

qt_add_qml_module(EyeHealth
    URI EyeHealth
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

# ---- tests ----
enable_testing()
qt_add_executable(tst_breakscheduler tests/tst_breakscheduler.cpp)
target_link_libraries(tst_breakscheduler PRIVATE eyehealth_core Qt6::Test)
add_test(NAME breakscheduler COMMAND tst_breakscheduler)
qt_add_executable(tst_appsettings tests/tst_appsettings.cpp)
target_link_libraries(tst_appsettings PRIVATE eyehealth_core Qt6::Test)
add_test(NAME appsettings COMMAND tst_appsettings)
```

Note: core/test/platform/ui files don't exist yet — for THIS task comment out the `eyehealth_core`, platform/ui sources, and tests block; they are uncommented in Tasks 4–7 as files appear. Skeleton for this task is only `src/main.cpp` + `qml/Main.qml`:

```cmake
# Task-2 temporary form:
qt_add_executable(EyeHealth WIN32 src/main.cpp)
target_link_libraries(EyeHealth PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Widgets Qt6::Svg)
qt_add_qml_module(EyeHealth URI EyeHealth VERSION 1.0 QML_FILES qml/Main.qml)
```

- [ ] **Step 3: Write minimal `src/main.cpp`**

```cpp
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("EyeHealth"));
    app.setApplicationName(QStringLiteral("EyeHealth"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));

    QQmlApplicationEngine engine;
    engine.loadFromModule("EyeHealth", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (app.arguments().contains(QStringLiteral("--selftest")))
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);
    return app.exec();
}
```

- [ ] **Step 4: Write minimal `qml/Main.qml`**

```qml
import QtQuick
Window {
    width: 380; height: 560; visible: true
    color: "#1e1f22"
    title: "EyeHealth"
}
```

- [ ] **Step 5: Write `CMakePresets.json`** (so CLion picks up the toolchain)

```json
{
  "version": 4,
  "configurePresets": [
    {
      "name": "mingw-qt",
      "generator": "Ninja",
      "binaryDir": "${sourceDir}/build",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug",
        "CMAKE_PREFIX_PATH": "C:/Qt/6.8.3/mingw_64",
        "CMAKE_CXX_COMPILER": "C:/Qt/Tools/mingw1310_64/bin/g++.exe"
      }
    }
  ]
}
```

- [ ] **Step 6: Delete root `main.cpp`**, configure + build + selftest

Run: `Configure; Build; .\build\EyeHealth.exe --selftest; $LASTEXITCODE`
Expected: builds clean; a dark window flashes ~1.5 s; exit code 0.

- [ ] **Step 7: Commit** — `feat: Qt Quick project skeleton with selftest flag`

---

### Task 3: Generated assets (icons + chime)

**Files:**
- Create: `tools/gen_chime.py`, `tools/gen_icon.py`, `resources/icons/eye.svg`, generated `resources/sounds/chime.wav`, `resources/app.ico`, `resources/app.rc`

**Interfaces:**
- Produces: resources at Qt paths `:/icons/eye.svg`, `:/sounds/chime.wav` (wired into CMake in Task 7); `resources/app.rc` compiled into exe icon.

- [ ] **Step 1: Write `resources/icons/eye.svg`** (minimal eye mark, accent color)

```svg
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">
  <path d="M4 32 Q32 6 60 32 Q32 58 4 32 Z" fill="none" stroke="#3574f0" stroke-width="5" stroke-linejoin="round"/>
  <circle cx="32" cy="32" r="11" fill="#3574f0"/>
  <circle cx="36" cy="28" r="3.5" fill="#dfe1e5"/>
</svg>
```

- [ ] **Step 2: Write `tools/gen_chime.py`** (stdlib only — soft two-tone "dink", 0.55 s)

```python
import math, struct, wave, os
RATE = 44100
def tone(freq, dur, vol, start):
    n = int(RATE * dur)
    for i in range(n):
        t = i / RATE
        env = math.exp(-4.5 * t)
        yield start + i, vol * env * math.sin(2 * math.pi * freq * t)
out = os.path.join(os.path.dirname(__file__), "..", "resources", "sounds", "chime.wav")
os.makedirs(os.path.dirname(out), exist_ok=True)
buf = [0.0] * int(RATE * 0.55)
for idx, v in tone(880.0, 0.45, 0.55, 0): buf[idx] += v
for idx, v in tone(1318.5, 0.40, 0.40, int(RATE * 0.12)):
    if idx < len(buf): buf[idx] += v
with wave.open(out, "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
    w.writeframes(b"".join(struct.pack("<h", max(-32767, min(32767, int(s * 32767)))) for s in buf))
print("wrote", out)
```

- [ ] **Step 3: Write `tools/gen_icon.py`** (stdlib only: draws the eye into RGBA pixels, encodes a PNG via zlib, wraps it in a single-image .ico)

```python
import math, os, struct, zlib
S = 256
px = bytearray(S * S * 4)
def put(x, y, r, g, b, a):
    if 0 <= x < S and 0 <= y < S:
        i = (y * S + x) * 4
        if a >= px[i + 3]:
            px[i:i + 4] = bytes((r, g, b, a))
ACC = (0x35, 0x74, 0xF0); LIGHT = (0xDF, 0xE1, 0xE5)
cx = cy = S / 2
# eye outline: two circular arcs (vesica piscis), stroke ~14px
R = 150; off = 90
for deg in range(0, 36000):
    a = math.radians(deg / 100.0)
    for (ox, oy) in ((cx, cy - off), (cx, cy + off)):
        x = ox + R * math.cos(a); y = oy + R * math.sin(a)
        # keep only the part inside the other circle -> almond shape
        other = (cx, cy + off) if oy < cy else (cx, cy - off)
        if (x - other[0]) ** 2 + (y - other[1]) ** 2 <= R * R:
            for dx in range(-7, 8):
                for dy in range(-7, 8):
                    if dx * dx + dy * dy <= 49:
                        put(int(x + dx), int(y + dy), *ACC, 255)
# iris + pupil + highlight
for y in range(S):
    for x in range(S):
        d2 = (x - cx) ** 2 + (y - cy) ** 2
        if d2 <= 44 ** 2: put(x, y, *ACC, 255)
        if (x - cx - 16) ** 2 + (y - cy + 16) ** 2 <= 12 ** 2: put(x, y, *LIGHT, 255)
def png_chunk(tag, data):
    c = struct.pack(">I", len(data)) + tag + data
    return c + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
raw = b"".join(b"\x00" + bytes(px[y * S * 4:(y + 1) * S * 4]) for y in range(S))
png = (b"\x89PNG\r\n\x1a\n"
       + png_chunk(b"IHDR", struct.pack(">IIBBBBB", S, S, 8, 6, 0, 0, 0))
       + png_chunk(b"IDAT", zlib.compress(raw, 9)) + png_chunk(b"IEND", b""))
root = os.path.join(os.path.dirname(__file__), "..", "resources")
ico = (struct.pack("<HHH", 0, 1, 1)
       + struct.pack("<BBBBHHII", 0, 0, 0, 0, 1, 32, len(png), 22) + png)
open(os.path.join(root, "app.ico"), "wb").write(ico)
print("wrote app.ico")
```

- [ ] **Step 4: Write `resources/app.rc`**

```rc
IDI_ICON1 ICON "app.ico"
```

- [ ] **Step 5: Run both generators**

Run: `& $py tools\gen_chime.py; & $py tools\gen_icon.py`
Expected: `wrote ...chime.wav`, `wrote app.ico`; verify `chime.wav` plays (optional: `(New-Object Media.SoundPlayer "resources\sounds\chime.wav").PlaySync()`) and `app.ico` opens in Explorer preview.

- [ ] **Step 6: Commit** — `feat: generated app icon, eye svg and chime sound assets`

---

### Task 4: core/AppSettings (TDD)

**Files:**
- Create: `src/core/AppSettings.h`, `src/core/AppSettings.cpp`, `tests/tst_appsettings.cpp`
- Modify: `CMakeLists.txt` (uncomment `eyehealth_core` lib + appsettings test)

**Interfaces:**
- Produces: `AppSettings(QObject*)` (auto storage: INI next to exe if a file named `portable` sits beside the exe, else native registry) and `AppSettings(const QString& iniPath, QObject*)` for tests. Q_PROPERTYs (all with WRITE + NOTIFY `<name>Changed`): `int workMinutes` (default 20), `int breakSeconds` (20), `QString language` ("" = auto), `int fullscreenBehavior` (0), `bool chimeEnabled` (true), `bool firstRunDone` (false), `bool startWithWindows` (false), `bool startMinimized` (false).

- [ ] **Step 1: Write failing test `tests/tst_appsettings.cpp`**

```cpp
#include <QtTest>
#include <QTemporaryDir>
#include "core/AppSettings.h"

class TestAppSettings : public QObject {
    Q_OBJECT
private slots:
    void defaults() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("t.ini"));
        QCOMPARE(s.workMinutes(), 20);
        QCOMPARE(s.breakSeconds(), 20);
        QCOMPARE(s.language(), QString());
        QCOMPARE(s.fullscreenBehavior(), 0);
        QCOMPARE(s.chimeEnabled(), true);
        QCOMPARE(s.firstRunDone(), false);
        QCOMPARE(s.startWithWindows(), false);
        QCOMPARE(s.startMinimized(), false);
    }
    void roundTrip() {
        QTemporaryDir dir;
        const QString ini = dir.filePath("t.ini");
        {
            AppSettings s(ini);
            s.setWorkMinutes(45); s.setBreakSeconds(60);
            s.setLanguage("tr"); s.setFullscreenBehavior(1);
            s.setChimeEnabled(false); s.setFirstRunDone(true);
            s.setStartWithWindows(true); s.setStartMinimized(true);
        }
        AppSettings s2(ini);
        QCOMPARE(s2.workMinutes(), 45);
        QCOMPARE(s2.breakSeconds(), 60);
        QCOMPARE(s2.language(), QStringLiteral("tr"));
        QCOMPARE(s2.fullscreenBehavior(), 1);
        QCOMPARE(s2.chimeEnabled(), false);
        QCOMPARE(s2.firstRunDone(), true);
        QCOMPARE(s2.startWithWindows(), true);
        QCOMPARE(s2.startMinimized(), true);
    }
    void notifies() {
        QTemporaryDir dir;
        AppSettings s(dir.filePath("t.ini"));
        QSignalSpy spy(&s, &AppSettings::workMinutesChanged);
        s.setWorkMinutes(30);
        QCOMPARE(spy.count(), 1);
        s.setWorkMinutes(30);           // same value -> no signal
        QCOMPARE(spy.count(), 1);
    }
};
QTEST_GUILESS_MAIN(TestAppSettings)
#include "tst_appsettings.moc"
```

- [ ] **Step 2: Uncomment core lib + appsettings test in CMake, create empty-ish header so configure fails on link, run test to verify it fails**

Run: `Configure; Build`
Expected: FAIL (AppSettings undefined).

- [ ] **Step 3: Implement `src/core/AppSettings.h`**

```cpp
#pragma once
#include <QObject>
#include <QSettings>
#include <memory>

class AppSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(int workMinutes READ workMinutes WRITE setWorkMinutes NOTIFY workMinutesChanged)
    Q_PROPERTY(int breakSeconds READ breakSeconds WRITE setBreakSeconds NOTIFY breakSecondsChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(int fullscreenBehavior READ fullscreenBehavior WRITE setFullscreenBehavior NOTIFY fullscreenBehaviorChanged)
    Q_PROPERTY(bool chimeEnabled READ chimeEnabled WRITE setChimeEnabled NOTIFY chimeEnabledChanged)
    Q_PROPERTY(bool firstRunDone READ firstRunDone WRITE setFirstRunDone NOTIFY firstRunDoneChanged)
    Q_PROPERTY(bool startWithWindows READ startWithWindows WRITE setStartWithWindows NOTIFY startWithWindowsChanged)
    Q_PROPERTY(bool startMinimized READ startMinimized WRITE setStartMinimized NOTIFY startMinimizedChanged)
public:
    explicit AppSettings(QObject *parent = nullptr);
    explicit AppSettings(const QString &iniPath, QObject *parent = nullptr);

    static bool isPortable();

    int workMinutes() const;        void setWorkMinutes(int v);
    int breakSeconds() const;       void setBreakSeconds(int v);
    QString language() const;       void setLanguage(const QString &v);
    int fullscreenBehavior() const; void setFullscreenBehavior(int v);
    bool chimeEnabled() const;      void setChimeEnabled(bool v);
    bool firstRunDone() const;      void setFirstRunDone(bool v);
    bool startWithWindows() const;  void setStartWithWindows(bool v);
    bool startMinimized() const;    void setStartMinimized(bool v);

signals:
    void workMinutesChanged();
    void breakSecondsChanged();
    void languageChanged();
    void fullscreenBehaviorChanged();
    void chimeEnabledChanged();
    void firstRunDoneChanged();
    void startWithWindowsChanged();
    void startMinimizedChanged();

private:
    std::unique_ptr<QSettings> m_s;
};
```

- [ ] **Step 4: Implement `src/core/AppSettings.cpp`**

```cpp
#include "AppSettings.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

static std::unique_ptr<QSettings> makeStore() {
    if (AppSettings::isPortable()) {
        const QString ini = QDir(QCoreApplication::applicationDirPath())
                                .filePath(QStringLiteral("EyeHealth.ini"));
        return std::make_unique<QSettings>(ini, QSettings::IniFormat);
    }
    return std::make_unique<QSettings>();
}

bool AppSettings::isPortable() {
    return QFileInfo::exists(QDir(QCoreApplication::applicationDirPath())
                                 .filePath(QStringLiteral("portable")));
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent), m_s(makeStore()) {}

AppSettings::AppSettings(const QString &iniPath, QObject *parent)
    : QObject(parent),
      m_s(std::make_unique<QSettings>(iniPath, QSettings::IniFormat)) {}

int AppSettings::workMinutes() const  { return m_s->value("workMinutes", 20).toInt(); }
int AppSettings::breakSeconds() const { return m_s->value("breakSeconds", 20).toInt(); }
QString AppSettings::language() const { return m_s->value("language").toString(); }
int AppSettings::fullscreenBehavior() const { return m_s->value("fullscreenBehavior", 0).toInt(); }
bool AppSettings::chimeEnabled() const { return m_s->value("chimeEnabled", true).toBool(); }
bool AppSettings::firstRunDone() const { return m_s->value("firstRunDone", false).toBool(); }
bool AppSettings::startWithWindows() const { return m_s->value("startWithWindows", false).toBool(); }
bool AppSettings::startMinimized() const { return m_s->value("startMinimized", false).toBool(); }

#define SETTER(Name, key, getter, T)                    \
    void AppSettings::Name(T v) {                       \
        if (getter() == v) return;                      \
        m_s->setValue(key, v);                          \
        emit key##Changed();                            \
    }
void AppSettings::setWorkMinutes(int v)  { if (workMinutes() == v) return;  m_s->setValue("workMinutes", v);  emit workMinutesChanged(); }
void AppSettings::setBreakSeconds(int v) { if (breakSeconds() == v) return; m_s->setValue("breakSeconds", v); emit breakSecondsChanged(); }
void AppSettings::setLanguage(const QString &v) { if (language() == v) return; m_s->setValue("language", v); emit languageChanged(); }
void AppSettings::setFullscreenBehavior(int v) { if (fullscreenBehavior() == v) return; m_s->setValue("fullscreenBehavior", v); emit fullscreenBehaviorChanged(); }
void AppSettings::setChimeEnabled(bool v) { if (chimeEnabled() == v) return; m_s->setValue("chimeEnabled", v); emit chimeEnabledChanged(); }
void AppSettings::setFirstRunDone(bool v) { if (firstRunDone() == v) return; m_s->setValue("firstRunDone", v); emit firstRunDoneChanged(); }
void AppSettings::setStartWithWindows(bool v) { if (startWithWindows() == v) return; m_s->setValue("startWithWindows", v); emit startWithWindowsChanged(); }
void AppSettings::setStartMinimized(bool v) { if (startMinimized() == v) return; m_s->setValue("startMinimized", v); emit startMinimizedChanged(); }
```
(Drop the unused SETTER macro when writing the real file — plain setters as shown below it.)

- [ ] **Step 5: Build and run test**

Run: `Configure; Build; .\build\tst_appsettings.exe`
Expected: `3 passed`.

- [ ] **Step 6: Commit** — `feat: AppSettings with portable INI detection and tests`

---

### Task 5: core/BreakScheduler (TDD)

**Files:**
- Create: `src/core/BreakScheduler.h`, `src/core/BreakScheduler.cpp`, `tests/tst_breakscheduler.cpp`
- Modify: `CMakeLists.txt` (uncomment breakscheduler test)

**Interfaces:**
- Produces:
  - `enum class BreakScheduler::State { Working=0, OnBreak=1, Suppressed=2, Paused=3 }` (Q_ENUM)
  - `enum class BreakScheduler::FullscreenBehavior { Postpone=0, SoundOnly=1, ShowAnyway=2 }`
  - setters: `setWorkDuration(int seconds)` (restarts countdown if Working), `setBreakDuration(int seconds)`, `setBehavior(FullscreenBehavior)`, `setFullscreenCheck(std::function<bool()>)`, `setClock(std::function<qint64()>)` (ms; tests inject).
  - slots: `start()`, `pause()`, `resume()`, `skipBreak()`, `postpone(int seconds)`, `beginBreakNow()`, `tick()` (advances exactly 1 s of logic; a 1000 ms internal QTimer drives it in production, started by `start()` — Qt Test without an event loop never fires it, so tests call `tick()` directly).
  - reads: `int remainingSeconds()`, `State state()`, `int workDuration()`, `int breakDuration()`
  - signals: `remainingChanged()`, `stateChanged()`, `breakStarted()`, `breakEnded()`, `chimeRequested()`

**Behavior contract (implement exactly):**
- `start()`: state=Working, remaining=workDuration, starts internal timer.
- Working tick: `--remaining`; at 0 → if fullscreen check absent or returns false → begin break; else by behavior: Postpone→state=Suppressed; SoundOnly→emit `chimeRequested()` once then state=Suppressed; ShowAnyway→begin break.
- begin break: state=OnBreak, remaining=breakDuration, emit `breakStarted()`.
- OnBreak tick: `--remaining`; at 0 → state=Working, remaining=workDuration, emit `breakEnded()`.
- Suppressed tick: if fullscreen check returns false → begin break (remaining not decremented while suppressed).
- `pause()` from any non-Paused state stores previous state, state=Paused; tick does nothing. `resume()` restores stored state.
- `postpone(s)`: from OnBreak (emit `breakEnded()`) or Suppressed → state=Working, remaining=s.
- `skipBreak()`: same as `postpone(workDuration())`.
- `beginBreakNow()`: from Working → begin break.
- Sleep detection inside `tick()`: with injected/system clock, if gap since previous tick > 90 000 ms: if Working → remaining=workDuration; if OnBreak → end break (as if finished). Then continue normal tick.
- `setWorkDuration` while Working also sets remaining=new value; `setBreakDuration` while OnBreak clamps remaining to new value if larger.
- All state/remaining mutations emit their NOTIFY signals.

- [ ] **Step 1: Write failing tests `tests/tst_breakscheduler.cpp`**

```cpp
#include <QtTest>
#include "core/BreakScheduler.h"

using S = BreakScheduler::State;
using FB = BreakScheduler::FullscreenBehavior;

static void ticks(BreakScheduler &b, int n) { for (int i = 0; i < n; ++i) b.tick(); }

class TestBreakScheduler : public QObject {
    Q_OBJECT
    qint64 m_now = 0;
    BreakScheduler *make(int workSec = 10, int breakSec = 5) {
        auto *b = new BreakScheduler(this);
        m_now = 1'000'000;
        b->setClock([this] { m_now += 1000; return m_now; });
        b->setWorkDuration(workSec);
        b->setBreakDuration(breakSec);
        b->start();
        return b;
    }
private slots:
    void startsWorking() {
        auto *b = make();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
    }
    void countsDown() {
        auto *b = make();
        ticks(*b, 3);
        QCOMPARE(b->remainingSeconds(), 7);
    }
    void breakStartsWhenWorkExpires() {
        auto *b = make();
        QSignalSpy started(b, &BreakScheduler::breakStarted);
        ticks(*b, 10);
        QCOMPARE(b->state(), S::OnBreak);
        QCOMPARE(b->remainingSeconds(), 5);
        QCOMPARE(started.count(), 1);
    }
    void breakEndsBackToWork() {
        auto *b = make();
        ticks(*b, 10);
        QSignalSpy ended(b, &BreakScheduler::breakEnded);
        ticks(*b, 5);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
        QCOMPARE(ended.count(), 1);
    }
    void fullscreenPostponesSilently() {
        auto *b = make();
        b->setBehavior(FB::Postpone);
        b->setFullscreenCheck([] { return true; });
        QSignalSpy chime(b, &BreakScheduler::chimeRequested);
        ticks(*b, 10);
        QCOMPARE(b->state(), S::Suppressed);
        QCOMPARE(chime.count(), 0);
    }
    void fullscreenSoundOnlyChimesOnce() {
        auto *b = make();
        b->setBehavior(FB::SoundOnly);
        b->setFullscreenCheck([] { return true; });
        QSignalSpy chime(b, &BreakScheduler::chimeRequested);
        ticks(*b, 12);
        QCOMPARE(b->state(), S::Suppressed);
        QCOMPARE(chime.count(), 1);
    }
    void fullscreenShowAnywayBreaks() {
        auto *b = make();
        b->setBehavior(FB::ShowAnyway);
        b->setFullscreenCheck([] { return true; });
        ticks(*b, 10);
        QCOMPARE(b->state(), S::OnBreak);
    }
    void suppressedReleasesWhenFullscreenEnds() {
        auto *b = make();
        bool fs = true;
        b->setFullscreenCheck([&fs] { return fs; });
        ticks(*b, 11);
        QCOMPARE(b->state(), S::Suppressed);
        fs = false;
        b->tick();
        QCOMPARE(b->state(), S::OnBreak);
    }
    void pauseFreezesAndResumeRestores() {
        auto *b = make();
        ticks(*b, 2);
        b->pause();
        ticks(*b, 5);
        QCOMPARE(b->state(), S::Paused);
        QCOMPARE(b->remainingSeconds(), 8);
        b->resume();
        QCOMPARE(b->state(), S::Working);
    }
    void postponeFromBreak() {
        auto *b = make();
        ticks(*b, 10);
        b->postpone(300);
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 300);
    }
    void skipBreakRestartsFullWork() {
        auto *b = make();
        ticks(*b, 10);
        b->skipBreak();
        QCOMPARE(b->state(), S::Working);
        QCOMPARE(b->remainingSeconds(), 10);
    }
    void beginBreakNowWorks() {
        auto *b = make();
        b->beginBreakNow();
        QCOMPARE(b->state(), S::OnBreak);
    }
    void sleepGapRestartsWorkTimer() {
        auto *b = make(600, 20);
        ticks(*b, 100);
        QCOMPARE(b->remainingSeconds(), 500);
        m_now += 10 * 60 * 1000;   // 10 min sleep
        b->tick();
        QCOMPARE(b->remainingSeconds(), 599); // reset then normal tick
    }
    void changingWorkDurationRestartsCountdown() {
        auto *b = make();
        ticks(*b, 4);
        b->setWorkDuration(120);
        QCOMPARE(b->remainingSeconds(), 120);
    }
};
QTEST_GUILESS_MAIN(TestBreakScheduler)
#include "tst_breakscheduler.moc"
```

- [ ] **Step 2: Run to verify failure** — `Configure; Build` → FAIL (BreakScheduler undefined).

- [ ] **Step 3: Implement `src/core/BreakScheduler.h`**

```cpp
#pragma once
#include <QObject>
#include <QDateTime>
#include <functional>

class QTimer;

class BreakScheduler : public QObject {
    Q_OBJECT
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
public:
    enum class State { Working = 0, OnBreak = 1, Suppressed = 2, Paused = 3 };
    Q_ENUM(State)
    enum class FullscreenBehavior { Postpone = 0, SoundOnly = 1, ShowAnyway = 2 };

    explicit BreakScheduler(QObject *parent = nullptr);

    void setWorkDuration(int seconds);
    void setBreakDuration(int seconds);
    void setBehavior(FullscreenBehavior b);
    void setFullscreenCheck(std::function<bool()> fn);
    void setClock(std::function<qint64()> nowMs);

    int remainingSeconds() const { return m_remaining; }
    State state() const { return m_state; }
    int workDuration() const { return m_workSec; }
    int breakDuration() const { return m_breakSec; }

public slots:
    void start();
    void pause();
    void resume();
    void skipBreak();
    void postpone(int seconds);
    void beginBreakNow();
    void tick();

signals:
    void remainingChanged();
    void stateChanged();
    void breakStarted();
    void breakEnded();
    void chimeRequested();

private:
    void setState(State s);
    void setRemaining(int r);
    void beginBreak();
    void endBreak();
    bool fullscreenActive() const;
    qint64 now() const;

    QTimer *m_timer;
    State m_state = State::Working;
    State m_beforePause = State::Working;
    int m_workSec = 20 * 60;
    int m_breakSec = 20;
    int m_remaining = 20 * 60;
    qint64 m_lastTickMs = 0;
    std::function<bool()> m_isFullscreen;
    std::function<qint64()> m_nowMs;
    FullscreenBehavior m_behavior = FullscreenBehavior::Postpone;
};
```

- [ ] **Step 4: Implement `src/core/BreakScheduler.cpp`**

```cpp
#include "BreakScheduler.h"
#include <QTimer>

namespace { constexpr qint64 kSleepGapMs = 90'000; }

BreakScheduler::BreakScheduler(QObject *parent) : QObject(parent), m_timer(new QTimer(this)) {
    m_timer->setInterval(1000);
    m_timer->setTimerType(Qt::VeryCoarseTimer);
    connect(m_timer, &QTimer::timeout, this, &BreakScheduler::tick);
}

qint64 BreakScheduler::now() const {
    return m_nowMs ? m_nowMs() : QDateTime::currentMSecsSinceEpoch();
}
bool BreakScheduler::fullscreenActive() const {
    return m_isFullscreen && m_isFullscreen();
}
void BreakScheduler::setState(State s) {
    if (m_state == s) return;
    m_state = s;
    emit stateChanged();
}
void BreakScheduler::setRemaining(int r) {
    if (m_remaining == r) return;
    m_remaining = r;
    emit remainingChanged();
}

void BreakScheduler::setWorkDuration(int seconds) {
    m_workSec = seconds;
    if (m_state == State::Working) setRemaining(seconds);
}
void BreakScheduler::setBreakDuration(int seconds) {
    m_breakSec = seconds;
    if (m_state == State::OnBreak && m_remaining > seconds) setRemaining(seconds);
}
void BreakScheduler::setBehavior(FullscreenBehavior b) { m_behavior = b; }
void BreakScheduler::setFullscreenCheck(std::function<bool()> fn) { m_isFullscreen = std::move(fn); }
void BreakScheduler::setClock(std::function<qint64()> nowMs) { m_nowMs = std::move(nowMs); }

void BreakScheduler::start() {
    setState(State::Working);
    setRemaining(m_workSec);
    m_lastTickMs = now();
    m_timer->start();
}
void BreakScheduler::pause() {
    if (m_state == State::Paused) return;
    m_beforePause = m_state;
    setState(State::Paused);
}
void BreakScheduler::resume() {
    if (m_state != State::Paused) return;
    setState(m_beforePause);
}
void BreakScheduler::skipBreak() { postpone(m_workSec); }
void BreakScheduler::postpone(int seconds) {
    if (m_state != State::OnBreak && m_state != State::Suppressed) return;
    const bool wasBreak = (m_state == State::OnBreak);
    setState(State::Working);
    setRemaining(seconds);
    if (wasBreak) emit breakEnded();
}
void BreakScheduler::beginBreakNow() {
    if (m_state == State::Working || m_state == State::Suppressed) beginBreak();
}
void BreakScheduler::beginBreak() {
    setState(State::OnBreak);
    setRemaining(m_breakSec);
    emit breakStarted();
}
void BreakScheduler::endBreak() {
    setState(State::Working);
    setRemaining(m_workSec);
    emit breakEnded();
}

void BreakScheduler::tick() {
    const qint64 t = now();
    if (m_lastTickMs > 0 && t - m_lastTickMs > kSleepGapMs) {
        if (m_state == State::Working) setRemaining(m_workSec);
        else if (m_state == State::OnBreak) endBreak();
    }
    m_lastTickMs = t;

    switch (m_state) {
    case State::Working:
        setRemaining(m_remaining - 1);
        if (m_remaining <= 0) {
            if (!fullscreenActive() || m_behavior == FullscreenBehavior::ShowAnyway) {
                beginBreak();
            } else {
                if (m_behavior == FullscreenBehavior::SoundOnly) emit chimeRequested();
                setState(State::Suppressed);
            }
        }
        break;
    case State::OnBreak:
        setRemaining(m_remaining - 1);
        if (m_remaining <= 0) endBreak();
        break;
    case State::Suppressed:
        if (!fullscreenActive()) beginBreak();
        break;
    case State::Paused:
        break;
    }
}
```

- [ ] **Step 5: Build, run tests** — `Configure; Build; .\build\tst_breakscheduler.exe` → Expected: all 14 pass.

- [ ] **Step 6: Commit** — `feat: BreakScheduler state machine with fullscreen policy and sleep detection`

---

### Task 6: platform/WinFullscreenDetector

**Files:**
- Create: `src/platform/FullscreenDetector.h`, `src/platform/win/WinFullscreenDetector.h`, `src/platform/win/WinFullscreenDetector.cpp`

**Interfaces:**
- Produces: `class FullscreenDetector { virtual bool isFullscreenAppActive() const = 0; }`; `WinFullscreenDetector` implementation. Consumed by Task 7 via `scheduler->setFullscreenCheck(...)`.

- [ ] **Step 1: Write `src/platform/FullscreenDetector.h`**

```cpp
#pragma once

class FullscreenDetector {
public:
    virtual ~FullscreenDetector() = default;
    virtual bool isFullscreenAppActive() const = 0;
};
```

- [ ] **Step 2: Write `src/platform/win/WinFullscreenDetector.h`**

```cpp
#pragma once
#include "platform/FullscreenDetector.h"

class WinFullscreenDetector : public FullscreenDetector {
public:
    bool isFullscreenAppActive() const override;
};
```

- [ ] **Step 3: Write `src/platform/win/WinFullscreenDetector.cpp`**

```cpp
#include "WinFullscreenDetector.h"
#include <windows.h>
#include <shellapi.h>

bool WinFullscreenDetector::isFullscreenAppActive() const {
    QUERY_USER_NOTIFICATION_STATE quns{};
    if (SUCCEEDED(SHQueryUserNotificationState(&quns))) {
        if (quns == QUNS_BUSY || quns == QUNS_RUNNING_D3D_FULL_SCREEN ||
            quns == QUNS_PRESENTATION_MODE)
            return true;
    }

    HWND hwnd = GetForegroundWindow();
    if (!hwnd) return false;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == GetCurrentProcessId()) return false;   // never treat our own windows as fullscreen

    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0)
        return false;                                  // desktop shell

    RECT wr{};
    if (!GetWindowRect(hwnd, &wr)) return false;
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return false;
    return wr.left <= mi.rcMonitor.left && wr.top <= mi.rcMonitor.top &&
           wr.right >= mi.rcMonitor.right && wr.bottom >= mi.rcMonitor.bottom;
}
```

- [ ] **Step 4: Add the three files to the `EyeHealth` target sources in CMake, build** — `Configure; Build` → compiles clean (functional check happens in Task 7's `--fullscreen-check` flag).

- [ ] **Step 5: Commit** — `feat: Win32 fullscreen detector behind platform interface`

---

### Task 7: AppController bridge + full main.cpp wiring

**Files:**
- Create: `src/ui/AppController.h`, `src/ui/AppController.cpp`
- Modify: `src/main.cpp`, `CMakeLists.txt` (add ui sources, resources, app.rc, final full form from Task 2 Step 2)

**Interfaces:**
- Consumes: `AppSettings`, `BreakScheduler`, `WinFullscreenDetector` as defined above.
- Produces (QML context property `App`):
  - `Q_PROPERTY(AppSettings* settings READ settings CONSTANT)`
  - `Q_PROPERTY(int remainingSeconds ...)` NOTIFY `remainingChanged`
  - `Q_PROPERTY(double progress ...)` (0→1 elapsed fraction of current phase) NOTIFY `remainingChanged`
  - `Q_PROPERTY(bool onBreak/paused/suppressed ...)` NOTIFY `stateChanged`
  - `Q_PROPERTY(bool startHidden READ startHidden CONSTANT)` (true when `--minimized` arg or (startMinimized && firstRunDone))
  - `Q_PROPERTY(QString appVersion READ appVersion CONSTANT)`
  - invokables: `togglePause()`, `breakNow()`, `skipBreak()`, `postponeBreak()` (300 s), `setLanguage(QString)` (loads `:/i18n/eyehealth_<code>.qm`, calls `engine->retranslate()`, persists), `quitApp()`, `formatTime(int seconds)` → "mm:ss"
  - signal: `showWindowRequested()` (tray activation)
- CMake additions:

```cmake
qt_add_resources(EyeHealth "assets"
    PREFIX "/"
    BASE resources
    FILES resources/icons/eye.svg resources/sounds/chime.wav
)
target_sources(EyeHealth PRIVATE resources/app.rc)
```

- [ ] **Step 1: Write `src/ui/AppController.h`**

```cpp
#pragma once
#include <QObject>
#include <QTranslator>
#include <memory>
#include "core/AppSettings.h"
#include "core/BreakScheduler.h"
#include "platform/FullscreenDetector.h"

class QQmlApplicationEngine;
class QSystemTrayIcon;
class QAction;
class QMenu;

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(AppSettings *settings READ settings CONSTANT)
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
    Q_PROPERTY(double progress READ progress NOTIFY remainingChanged)
    Q_PROPERTY(bool onBreak READ onBreak NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool suppressed READ suppressed NOTIFY stateChanged)
    Q_PROPERTY(bool startHidden READ startHidden CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
public:
    explicit AppController(QQmlApplicationEngine *engine, QObject *parent = nullptr);

    AppSettings *settings() { return &m_settings; }
    int remainingSeconds() const { return m_scheduler.remainingSeconds(); }
    double progress() const;
    bool onBreak() const { return m_scheduler.state() == BreakScheduler::State::OnBreak; }
    bool paused() const { return m_scheduler.state() == BreakScheduler::State::Paused; }
    bool suppressed() const { return m_scheduler.state() == BreakScheduler::State::Suppressed; }
    bool startHidden() const { return m_startHidden; }
    QString appVersion() const;

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void breakNow();
    Q_INVOKABLE void skipBreak();
    Q_INVOKABLE void postponeBreak();
    Q_INVOKABLE void setLanguage(const QString &code);
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE QString formatTime(int seconds) const;

signals:
    void remainingChanged();
    void stateChanged();
    void showWindowRequested();

private:
    void applyLanguage(const QString &code, bool persist);
    void setupTray();
    void retranslateTray();
    void playChime();
    void applyAutostart();

    QQmlApplicationEngine *m_engine;
    AppSettings m_settings;
    BreakScheduler m_scheduler;
    std::unique_ptr<FullscreenDetector> m_detector;
    QTranslator m_translator;
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_trayMenu = nullptr;
    QAction *m_actShow = nullptr, *m_actPause = nullptr, *m_actQuit = nullptr;
    bool m_startHidden = false;
    QString m_langInEffect;
};
```

- [ ] **Step 2: Write `src/ui/AppController.cpp`**

```cpp
#include "AppController.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QFile>
#include <QDir>
#include <QLocale>
#include <QSettings>
#include <windows.h>
#include <mmsystem.h>
#include "platform/win/WinFullscreenDetector.h"

AppController::AppController(QQmlApplicationEngine *engine, QObject *parent)
    : QObject(parent), m_engine(engine),
      m_detector(std::make_unique<WinFullscreenDetector>()) {

    m_startHidden = QCoreApplication::arguments().contains(QStringLiteral("--minimized"))
                    || (m_settings.startMinimized() && m_settings.firstRunDone());

    // settings -> scheduler
    auto syncWork  = [this] { m_scheduler.setWorkDuration(m_settings.workMinutes() * 60); };
    auto syncBreak = [this] { m_scheduler.setBreakDuration(m_settings.breakSeconds()); };
    auto syncFb    = [this] {
        m_scheduler.setBehavior(
            static_cast<BreakScheduler::FullscreenBehavior>(m_settings.fullscreenBehavior()));
    };
    connect(&m_settings, &AppSettings::workMinutesChanged, this, syncWork);
    connect(&m_settings, &AppSettings::breakSecondsChanged, this, syncBreak);
    connect(&m_settings, &AppSettings::fullscreenBehaviorChanged, this, syncFb);
    connect(&m_settings, &AppSettings::startWithWindowsChanged, this, [this] { applyAutostart(); });
    syncWork(); syncBreak(); syncFb();

    m_scheduler.setFullscreenCheck([this] { return m_detector->isFullscreenAppActive(); });

    connect(&m_scheduler, &BreakScheduler::remainingChanged, this, &AppController::remainingChanged);
    connect(&m_scheduler, &BreakScheduler::stateChanged, this, &AppController::stateChanged);
    connect(&m_scheduler, &BreakScheduler::chimeRequested, this, [this] { playChime(); });
    connect(&m_scheduler, &BreakScheduler::breakStarted, this, [this] {
        if (m_settings.chimeEnabled()) playChime();
    });

    QString lang = m_settings.language();
    if (lang.isEmpty())
        lang = QLocale::system().name().startsWith(QStringLiteral("tr")) ? QStringLiteral("tr")
                                                                         : QStringLiteral("en");
    applyLanguage(lang, false);

    setupTray();
    applyAutostart();
    m_scheduler.start();
}

double AppController::progress() const {
    const int total = onBreak() ? m_scheduler.breakDuration() : m_scheduler.workDuration();
    if (total <= 0) return 0.0;
    return 1.0 - static_cast<double>(m_scheduler.remainingSeconds()) / total;
}

QString AppController::appVersion() const { return QCoreApplication::applicationVersion(); }

void AppController::togglePause() {
    if (paused()) m_scheduler.resume(); else m_scheduler.pause();
    retranslateTray();
}
void AppController::breakNow()      { m_scheduler.beginBreakNow(); }
void AppController::skipBreak()     { m_scheduler.skipBreak(); }
void AppController::postponeBreak() { m_scheduler.postpone(300); }
void AppController::quitApp()       { QCoreApplication::quit(); }

QString AppController::formatTime(int seconds) const {
    const int m = seconds / 60, s = seconds % 60;
    return QStringLiteral("%1:%2").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
}

void AppController::setLanguage(const QString &code) { applyLanguage(code, true); }

void AppController::applyLanguage(const QString &code, bool persist) {
    if (m_langInEffect == code) { if (persist) m_settings.setLanguage(code); return; }
    qApp->removeTranslator(&m_translator);
    if (code != QLatin1String("en")) {
        if (m_translator.load(QStringLiteral(":/i18n/eyehealth_%1.qm").arg(code)))
            qApp->installTranslator(&m_translator);
    }
    m_langInEffect = code;
    if (persist) m_settings.setLanguage(code);
    if (m_engine) m_engine->retranslate();
    retranslateTray();
}

void AppController::setupTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    m_tray = new QSystemTrayIcon(QIcon(QStringLiteral(":/icons/eye.svg")), this);
    m_trayMenu = new QMenu;
    m_actShow  = m_trayMenu->addAction(QString(), this, [this] { emit showWindowRequested(); });
    m_actPause = m_trayMenu->addAction(QString(), this, [this] { togglePause(); });
    m_trayMenu->addSeparator();
    m_actQuit  = m_trayMenu->addAction(QString(), this, [this] { quitApp(); });
    m_tray->setContextMenu(m_trayMenu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason r) {
        if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick)
            emit showWindowRequested();
    });
    connect(&m_scheduler, &BreakScheduler::remainingChanged, this, [this] {
        m_tray->setToolTip(tr("EyeHealth — next break in %1").arg(formatTime(remainingSeconds())));
    });
    retranslateTray();
    m_tray->show();
}

void AppController::retranslateTray() {
    if (!m_tray) return;
    m_actShow->setText(tr("Open EyeHealth"));
    m_actPause->setText(paused() ? tr("Resume") : tr("Pause"));
    m_actQuit->setText(tr("Quit"));
}

void AppController::playChime() {
    static QByteArray wav;
    if (wav.isEmpty()) {
        QFile f(QStringLiteral(":/sounds/chime.wav"));
        if (f.open(QIODevice::ReadOnly)) wav = f.readAll();
    }
    if (!wav.isEmpty())
        PlaySoundW(reinterpret_cast<LPCWSTR>(wav.constData()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void AppController::applyAutostart() {
    if (AppSettings::isPortable() && !m_settings.startWithWindows()) return;
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    if (m_settings.startWithWindows()) {
        const QString cmd = QLatin1Char('"')
            + QDir::toNativeSeparators(QCoreApplication::applicationFilePath())
            + QStringLiteral("\" --minimized");
        run.setValue(QStringLiteral("EyeHealth"), cmd);
    } else {
        run.remove(QStringLiteral("EyeHealth"));
    }
}
```

- [ ] **Step 3: Update `src/main.cpp` to final form**

```cpp
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QIcon>
#include <QTimer>
#include "ui/AppController.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("EyeHealth"));
    app.setApplicationName(QStringLiteral("EyeHealth"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/eye.svg")));
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    AppController controller(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    engine.loadFromModule("EyeHealth", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (app.arguments().contains(QStringLiteral("--selftest")))
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);
    return app.exec();
}
```

- [ ] **Step 4: Move CMakeLists.txt to its final full form** (Task 2 Step 2 listing + resources block above; all sources now exist).

- [ ] **Step 5: Build + selftest + tests**

Run: `Configure; Build; .\build\EyeHealth.exe --selftest; $LASTEXITCODE; .\build\tst_breakscheduler.exe; .\build\tst_appsettings.exe`
Expected: exit 0; tray icon appears briefly; all tests pass.

- [ ] **Step 6: Commit** — `feat: AppController bridge with tray, chime, autostart and language switching`

---

### Task 8: QML theme + reusable components

**Files:**
- Create: `qml/Theme.qml` (singleton), `qml/components/AccentButton.qml`, `qml/components/GhostButton.qml`, `qml/components/AppSwitch.qml`, `qml/components/AppRadio.qml`, `qml/components/PillSelector.qml`, `qml/components/CircularTimer.qml`, `qml/components/DurationPicker.qml`
- Modify: `CMakeLists.txt` (add QML files; mark Theme singleton)

**Interfaces:**
- Produces (used by every later QML task):
  - `Theme` singleton: colors per Global Constraints + `radius`, `fontFamily`.
  - `AccentButton { text }`, `GhostButton { text; property color borderClr }` — standard Button API.
  - `AppSwitch { text; checked }` — Switch with accent styling, label on left.
  - `AppRadio { text; description; checked }` — radio row with optional dim description line.
  - `PillSelector { model: [{text, value}]; currentValue; signal picked(var value) }`.
  - `CircularTimer { progress (0..1); timeText; captionText; size }`.
  - `DurationPicker { label; presets: [{text, value}]; currentValue; customUnitSuffix; customMax; signal picked(int value) }` — pills + a "Custom" pill revealing a SpinBox.

CMake: add to `qt_add_qml_module` `QML_FILES` all files above, and before the module call:

```cmake
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
```

- [ ] **Step 1: `qml/Theme.qml`**

```qml
pragma Singleton
import QtQuick

QtObject {
    readonly property color bg: "#1e1f22"
    readonly property color surface: "#2b2d30"
    readonly property color surfaceHover: "#35373b"
    readonly property color border: "#393b40"
    readonly property color text: "#dfe1e5"
    readonly property color textDim: "#9da0a8"
    readonly property color accent: "#3574f0"
    readonly property color accentHover: "#4c84f2"
    readonly property color danger: "#db5c5c"
    readonly property int radius: 8
    readonly property string fontFamily: "Segoe UI"
}
```

- [ ] **Step 2: `qml/components/AccentButton.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    font.weight: Font.Medium
    padding: 9; leftPadding: 18; rightPadding: 18
    contentItem: Text {
        text: root.text; color: "white"; font: root.font
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down ? Qt.darker(Theme.accent, 1.15)
             : root.hovered ? Theme.accentHover : Theme.accent
        Behavior on color { ColorAnimation { duration: 100 } }
    }
}
```

- [ ] **Step 3: `qml/components/GhostButton.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Button {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    padding: 9; leftPadding: 16; rightPadding: 16
    contentItem: Text {
        text: root.text; color: root.hovered ? Theme.text : Theme.textDim
        font: root.font
        horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
        Behavior on color { ColorAnimation { duration: 100 } }
    }
    background: Rectangle {
        radius: Theme.radius
        color: root.down ? Theme.surfaceHover : root.hovered ? Theme.surface : "transparent"
        border.color: Theme.border; border.width: 1
        Behavior on color { ColorAnimation { duration: 100 } }
    }
}
```

- [ ] **Step 4: `qml/components/AppSwitch.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Switch {
    id: root
    font.family: Theme.fontFamily
    font.pixelSize: 13
    indicator: Rectangle {
        implicitWidth: 40; implicitHeight: 22
        x: root.width - width; y: (root.height - height) / 2
        radius: height / 2
        color: root.checked ? Theme.accent : Theme.surface
        border.color: root.checked ? Theme.accent : Theme.border
        Behavior on color { ColorAnimation { duration: 120 } }
        Rectangle {
            width: 16; height: 16; radius: 8
            y: 3; x: root.checked ? parent.width - width - 3 : 3
            color: "white"
            Behavior on x { NumberAnimation { duration: 120; easing.type: Easing.OutCubic } }
        }
    }
    contentItem: Text {
        text: root.text; color: Theme.text; font: root.font
        verticalAlignment: Text.AlignVCenter
        rightPadding: root.indicator.width + 12
    }
}
```

- [ ] **Step 5: `qml/components/AppRadio.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

RadioButton {
    id: root
    property string description: ""
    font.family: Theme.fontFamily
    font.pixelSize: 13
    indicator: Rectangle {
        implicitWidth: 18; implicitHeight: 18; radius: 9
        y: 2
        color: "transparent"
        border.color: root.checked ? Theme.accent : Theme.border
        border.width: 2
        Rectangle {
            anchors.centerIn: parent
            width: 8; height: 8; radius: 4
            color: Theme.accent
            visible: root.checked
        }
    }
    contentItem: Column {
        leftPadding: root.indicator.width + 10
        spacing: 2
        Text { text: root.text; color: Theme.text; font: root.font; wrapMode: Text.Wrap; width: parent.width - parent.leftPadding }
        Text {
            text: root.description; visible: root.description !== ""
            color: Theme.textDim; font.family: Theme.fontFamily; font.pixelSize: 11
            wrapMode: Text.Wrap; width: parent.width - parent.leftPadding
        }
    }
}
```

- [ ] **Step 6: `qml/components/PillSelector.qml`**

```qml
import QtQuick
import EyeHealth

Flow {
    id: root
    property var model: []          // [{text, value}]
    property var currentValue
    signal picked(var value)
    spacing: 6

    Repeater {
        model: root.model
        Rectangle {
            required property var modelData
            readonly property bool active: modelData.value === root.currentValue
            width: label.implicitWidth + 24; height: 30
            radius: 15
            color: active ? Theme.accent : mouse.hovered ? Theme.surfaceHover : Theme.surface
            border.color: active ? Theme.accent : Theme.border
            Behavior on color { ColorAnimation { duration: 100 } }
            Text {
                id: label
                anchors.centerIn: parent
                text: parent.modelData.text
                color: parent.active ? "white" : Theme.text
                font.family: Theme.fontFamily; font.pixelSize: 12
            }
            HoverHandler { id: mouse }
            TapHandler { onTapped: root.picked(parent.modelData.value) }
        }
    }
}
```
(Note: inside the delegate use `parent.modelData` carefully — delegate root IS the Rectangle, so `modelData.text` resolves directly; adjust `parent.` references to plain ids if the engine complains.)

- [ ] **Step 7: `qml/components/CircularTimer.qml`**

```qml
import QtQuick
import QtQuick.Shapes
import EyeHealth

Item {
    id: root
    property real progress: 0
    property string timeText: "00:00"
    property string captionText: ""
    property int size: 220
    width: size; height: size

    Shape {
        anchors.fill: parent
        antialiasing: true
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: Theme.surface; strokeWidth: 10
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - 8; radiusY: root.height / 2 - 8
                startAngle: -90; sweepAngle: 360
            }
        }
        ShapePath {
            strokeColor: Theme.accent; strokeWidth: 10
            fillColor: "transparent"; capStyle: ShapePath.RoundCap
            PathAngleArc {
                centerX: root.width / 2; centerY: root.height / 2
                radiusX: root.width / 2 - 8; radiusY: root.height / 2 - 8
                startAngle: -90
                sweepAngle: 360 * root.progress
                Behavior on sweepAngle { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }
        }
    }
    Column {
        anchors.centerIn: parent
        spacing: 4
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.timeText; color: Theme.text
            font.family: Theme.fontFamily; font.pixelSize: 44; font.weight: Font.Light
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.captionText; color: Theme.textDim
            font.family: Theme.fontFamily; font.pixelSize: 12
        }
    }
}
```

- [ ] **Step 8: `qml/components/DurationPicker.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Column {
    id: root
    property string label: ""
    property var presets: []            // [{text, value}]
    property int currentValue: 0
    property string customUnitSuffix: ""
    property int customMax: 180
    signal picked(int value)

    readonly property bool isCustom: !presets.some(p => p.value === currentValue)
    spacing: 8

    Text {
        text: root.label; color: Theme.textDim
        font.family: Theme.fontFamily; font.pixelSize: 12
        font.letterSpacing: 0.5
    }
    PillSelector {
        width: parent.width
        model: root.presets.concat([{ text: qsTr("Custom"), value: -1 }])
        currentValue: root.isCustom ? -1 : root.currentValue
        onPicked: v => { if (v !== -1) root.picked(v); else custom.visible = true }
    }
    Row {
        id: custom
        visible: root.isCustom
        spacing: 8
        SpinBox {
            id: spin
            from: 1; to: root.customMax
            value: root.currentValue > 0 ? root.currentValue : 1
            editable: true
            font.family: Theme.fontFamily; font.pixelSize: 13
            contentItem: TextInput {
                text: spin.textFromValue(spin.value, spin.locale)
                color: Theme.text; font: spin.font
                horizontalAlignment: Qt.AlignHCenter; verticalAlignment: Qt.AlignVCenter
                readOnly: !spin.editable
                validator: spin.validator
            }
            background: Rectangle { radius: Theme.radius; color: Theme.surface; border.color: Theme.border }
            up.indicator: Rectangle {
                x: spin.width - width; height: spin.height; width: 28
                color: spin.up.hovered ? Theme.surfaceHover : "transparent"; radius: Theme.radius
                Text { anchors.centerIn: parent; text: "+"; color: Theme.text; font.pixelSize: 15 }
            }
            down.indicator: Rectangle {
                height: spin.height; width: 28
                color: spin.down.hovered ? Theme.surfaceHover : "transparent"; radius: Theme.radius
                Text { anchors.centerIn: parent; text: "−"; color: Theme.text; font.pixelSize: 15 }
            }
            onValueModified: root.picked(value)
        }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: root.customUnitSuffix; color: Theme.textDim
            font.family: Theme.fontFamily; font.pixelSize: 12
        }
    }
}
```

- [ ] **Step 9: Add all files to CMake QML_FILES + singleton property, build + selftest** — Expected: builds; window still shows (components not yet used).

- [ ] **Step 10: Commit** — `feat: dark theme singleton and reusable QML components`

---

### Task 9: Main window chrome + HomeView

**Files:**
- Create: `qml/HomeView.qml`
- Modify: `qml/Main.qml` (full rewrite below), `CMakeLists.txt` (add HomeView.qml)

**Interfaces:**
- Consumes: `App` context property (Task 7), Theme/components (Task 8).
- Produces: `Main.qml` with `StackView id: stack` reachable via `root.stack` for Settings/Guide/Wizard tasks; window functions `showApp()`. Placeholder wizard/overlay hooks to be filled by Tasks 10/12 (Main.qml below already references `BreakOverlay.qml` and `FirstRunWizard.qml` — create them as stubs in THIS task so it builds, real content comes later).

- [ ] **Step 1: Rewrite `qml/Main.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

ApplicationWindow {
    id: win
    width: 380; height: 600
    minimumWidth: 380; minimumHeight: 600
    visible: !App.startHidden
    flags: Qt.Window | Qt.FramelessWindowHint
    color: "transparent"
    title: "EyeHealth"

    function showApp() { win.show(); win.raise(); win.requestActivate() }

    Connections {
        target: App
        function onShowWindowRequested() { win.showApp() }
    }

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: Theme.bg
        border.color: Theme.border; border.width: 1

        // ---- title bar ----
        Item {
            id: titleBar
            width: parent.width; height: 42
            DragHandler {
                target: null
                onActiveChanged: if (active) win.startSystemMove()
            }
            Row {
                anchors.verticalCenter: parent.verticalCenter
                x: 14; spacing: 8
                Image { source: "qrc:/icons/eye.svg"; width: 18; height: 18; sourceSize: Qt.size(36, 36) }
                Text {
                    text: "EyeHealth"; color: Theme.text
                    font.family: Theme.fontFamily; font.pixelSize: 13; font.weight: Font.DemiBold
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
            Row {
                anchors.right: parent.right; anchors.top: parent.top
                Repeater {
                    model: [
                        { glyph: "—", act: () => win.showMinimized() },
                        { glyph: "✕", act: () => win.hide() }
                    ]
                    Rectangle {
                        required property var modelData
                        width: 40; height: 42
                        color: hov.hovered ? Theme.surfaceHover : "transparent"
                        topRightRadius: modelData.glyph === "✕" ? 12 : 0
                        Text {
                            anchors.centerIn: parent; text: parent.modelData.glyph
                            color: Theme.textDim; font.pixelSize: 12
                        }
                        HoverHandler { id: hov }
                        TapHandler { onTapped: parent.modelData.act() }
                    }
                }
            }
        }

        StackView {
            id: stack
            anchors.top: titleBar.bottom
            anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
            anchors.margins: 20
            anchors.topMargin: 0
            initialItem: App.settings.firstRunDone ? homeComp : wizardComp
            pushEnter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
            pushExit:  Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
            popEnter:  Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 150 } }
            popExit:   Transition { NumberAnimation { property: "opacity"; from: 1; to: 0; duration: 150 } }
        }
        Component { id: homeComp; HomeView { stackRef: stack } }
        Component { id: wizardComp; FirstRunWizard { stackRef: stack; homeComponent: homeComp } }
    }

    // one break overlay per screen
    Instantiator {
        model: Qt.application.screens
        delegate: BreakOverlay { required property var modelData; targetScreen: modelData }
    }
}
```

- [ ] **Step 2: Write `qml/HomeView.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property var stackRef

    ColumnLayout {
        anchors.fill: parent
        spacing: 18

        CircularTimer {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 8
            progress: App.progress
            timeText: App.formatTime(App.remainingSeconds)
            captionText: App.onBreak ? qsTr("Break — look far away")
                        : App.paused ? qsTr("Paused")
                        : App.suppressed ? qsTr("Waiting for fullscreen app")
                        : qsTr("Until next break")
        }

        DurationPicker {
            Layout.fillWidth: true
            label: qsTr("WORK DURATION")
            presets: [
                { text: qsTr("10 min"), value: 10 }, { text: qsTr("20 min"), value: 20 },
                { text: qsTr("30 min"), value: 30 }, { text: qsTr("45 min"), value: 45 },
                { text: qsTr("60 min"), value: 60 }
            ]
            currentValue: App.settings.workMinutes
            customUnitSuffix: qsTr("minutes")
            customMax: 240
            onPicked: v => App.settings.workMinutes = v
        }

        DurationPicker {
            Layout.fillWidth: true
            label: qsTr("BREAK DURATION")
            presets: [
                { text: qsTr("20 sec"), value: 20 }, { text: qsTr("1 min"), value: 60 },
                { text: qsTr("5 min"), value: 300 }
            ]
            currentValue: App.settings.breakSeconds
            customUnitSuffix: qsTr("seconds")
            customMax: 1800
            onPicked: v => App.settings.breakSeconds = v
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            AccentButton {
                Layout.fillWidth: true
                text: App.paused ? qsTr("Resume") : qsTr("Pause")
                onClicked: App.togglePause()
            }
            GhostButton {
                Layout.fillWidth: true
                text: qsTr("Break now")
                onClicked: App.breakNow()
            }
            GhostButton {
                text: "⚙"
                onClicked: root.stackRef.push("SettingsView.qml")
            }
        }
    }
}
```

- [ ] **Step 3: Create stub `qml/BreakOverlay.qml` and stub `qml/FirstRunWizard.qml`** (so Main.qml loads; replaced in Tasks 10 & 12)

```qml
// qml/BreakOverlay.qml (stub)
import QtQuick
Window { property var targetScreen; visible: false }
```

```qml
// qml/FirstRunWizard.qml (stub)
import QtQuick
import EyeHealth
Item {
    property var stackRef
    property var homeComponent
    Component.onCompleted: { App.settings.firstRunDone = true; stackRef.replace(homeComponent) }
}
```

Also create stub `qml/SettingsView.qml` (Task 11 fills it):

```qml
// qml/SettingsView.qml (stub)
import QtQuick
Item {}
```

- [ ] **Step 4: Add all new QML files to CMake, build, run interactively**

Run: `Configure; Build; .\build\EyeHealth.exe`
Expected (manual): frameless dark window, circular countdown ticking, pills change durations and countdown restarts, Pause/Resume works, "Break now" flips state caption (overlay still stub), ✕ hides to tray, tray "Open EyeHealth" restores.

- [ ] **Step 5: Commit** — `feat: frameless main window and home view with circular timer`

---

### Task 10: BreakOverlay (multi-monitor)

**Files:**
- Modify: `qml/BreakOverlay.qml` (replace stub)

**Interfaces:**
- Consumes: `App.onBreak`, `App.remainingSeconds`, `App.formatTime`, `App.skipBreak()`, `App.postponeBreak()`; `targetScreen` set by Main.qml Instantiator.

- [ ] **Step 1: Replace `qml/BreakOverlay.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import EyeHealth

Window {
    id: overlay
    property var targetScreen

    screen: targetScreen
    flags: Qt.FramelessWindowHint | Qt.WindowStaysOnTopHint | Qt.Tool
    color: "transparent"
    visible: App.onBreak
    onVisibleChanged: {
        if (visible) {
            x = targetScreen.virtualX; y = targetScreen.virtualY
            width = targetScreen.width; height = targetScreen.height
            tip.pick()
            fade.restart()
        }
    }

    Rectangle {
        id: sheet
        anchors.fill: parent
        color: Theme.bg
        opacity: 0
        NumberAnimation { id: fade; target: sheet; property: "opacity"; from: 0; to: 0.96; duration: 450 }

        Column {
            anchors.centerIn: parent
            spacing: 18
            width: Math.min(560, overlay.width - 80)

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: App.formatTime(App.remainingSeconds)
                color: Theme.text
                font.family: Theme.fontFamily; font.pixelSize: 96; font.weight: Font.Light
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Look at something at least 20 meters away")
                color: Theme.text
                font.family: Theme.fontFamily; font.pixelSize: 20
                horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; width: parent.width
            }
            Text {
                id: tip
                property var tips: [
                    qsTr("Blink slowly 10 times to refresh your tear film."),
                    qsTr("Roll your eyes gently in a full circle, both directions."),
                    qsTr("Focus on your fingertip, then on the farthest object you can see."),
                    qsTr("Close your eyes tightly for two seconds, then relax them."),
                    qsTr("Stand up and stretch — your back needs breaks too.")
                ]
                function pick() { text = tips[Math.floor(Math.random() * tips.length)] }
                anchors.horizontalCenter: parent.horizontalCenter
                color: Theme.textDim
                font.family: Theme.fontFamily; font.pixelSize: 14
                horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap; width: parent.width
            }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12
                topPadding: 14
                GhostButton { text: qsTr("Skip break"); onClicked: App.skipBreak() }
                GhostButton { text: qsTr("+5 minutes"); onClicked: App.postponeBreak() }
            }
        }
    }
}
```

- [ ] **Step 2: Build + manual verify** — run app, click "Break now": every monitor dims with countdown; Skip and +5 close it; break auto-ends back to work.

- [ ] **Step 3: Commit** — `feat: full-screen break overlay on all monitors`

---

### Task 11: SettingsView + GuideView (in-app guide)

**Files:**
- Create: `qml/GuideView.qml`
- Modify: `qml/SettingsView.qml` (replace stub), `CMakeLists.txt` (add GuideView.qml)

**Interfaces:**
- Consumes: `App.settings.*`, `App.setLanguage`, components; `stackRef` push/pop pattern: views pushed with `stack.push("GuideView.qml")` read `StackView.view` attached property for pop.

- [ ] **Step 1: Replace `qml/SettingsView.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Flickable {
    id: root
    contentHeight: col.implicitHeight
    clip: true

    ColumnLayout {
        id: col
        width: root.width
        spacing: 16

        RowLayout {
            spacing: 8
            GhostButton { text: "←"; onClicked: root.StackView.view.pop() }
            Text {
                text: qsTr("Settings"); color: Theme.text
                font.family: Theme.fontFamily; font.pixelSize: 16; font.weight: Font.DemiBold
            }
        }

        Text {
            text: qsTr("LANGUAGE"); color: Theme.textDim
            font.family: Theme.fontFamily; font.pixelSize: 12; font.letterSpacing: 0.5
        }
        PillSelector {
            Layout.fillWidth: true
            model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
            currentValue: App.settings.language === "" ? (Qt.locale().name.startsWith("tr") ? "tr" : "en")
                                                       : App.settings.language
            onPicked: v => App.setLanguage(v)
        }

        Text {
            text: qsTr("WHEN A FULLSCREEN APP IS ACTIVE"); color: Theme.textDim
            font.family: Theme.fontFamily; font.pixelSize: 12; font.letterSpacing: 0.5
        }
        ColumnLayout {
            spacing: 10
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Postpone the break silently")
                description: qsTr("The break waits until you leave fullscreen. No interruption at all.")
                checked: App.settings.fullscreenBehavior === 0
                onClicked: App.settings.fullscreenBehavior = 0
            }
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Play a soft chime only")
                description: qsTr("You hear a short sound when it's time, the break itself waits.")
                checked: App.settings.fullscreenBehavior === 1
                onClicked: App.settings.fullscreenBehavior = 1
            }
            AppRadio {
                Layout.fillWidth: true
                text: qsTr("Show the break anyway")
                description: qsTr("The break overlay appears even over games and videos.")
                checked: App.settings.fullscreenBehavior === 2
                onClicked: App.settings.fullscreenBehavior = 2
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Chime when a break starts")
            checked: App.settings.chimeEnabled
            onToggled: App.settings.chimeEnabled = checked
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Start with Windows")
            checked: App.settings.startWithWindows
            onToggled: App.settings.startWithWindows = checked
        }
        AppSwitch {
            Layout.fillWidth: true
            text: qsTr("Start minimized to tray")
            checked: App.settings.startMinimized
            onToggled: App.settings.startMinimized = checked
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.border }

        GhostButton {
            Layout.fillWidth: true
            text: qsTr("👁  Eye Health Guide")
            onClicked: root.StackView.view.push("GuideView.qml")
        }

        Text {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("EyeHealth v%1 — open source, MIT").arg(App.appVersion)
            color: Theme.textDim
            font.family: Theme.fontFamily; font.pixelSize: 11
        }
    }
}
```

- [ ] **Step 2: Write `qml/GuideView.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Flickable {
    id: root
    contentHeight: col.implicitHeight
    clip: true

    component Section: ColumnLayout {
        property string heading: ""
        property string body: ""
        Layout.fillWidth: true
        spacing: 6
        Text {
            text: heading; color: Theme.accent
            font.family: Theme.fontFamily; font.pixelSize: 14; font.weight: Font.DemiBold
        }
        Text {
            Layout.fillWidth: true
            text: body; color: Theme.text
            font.family: Theme.fontFamily; font.pixelSize: 13
            wrapMode: Text.Wrap; lineHeight: 1.35
        }
    }

    ColumnLayout {
        id: col
        width: root.width
        spacing: 20

        RowLayout {
            spacing: 8
            GhostButton { text: "←"; onClicked: root.StackView.view.pop() }
            Text {
                text: qsTr("Eye Health Guide"); color: Theme.text
                font.family: Theme.fontFamily; font.pixelSize: 16; font.weight: Font.DemiBold
            }
        }

        Section {
            heading: qsTr("The 20-20-20 rule")
            body: qsTr("Every 20 minutes, look at something at least 20 feet (about 6 meters) away for at least 20 seconds. This relaxes the focusing muscle inside your eye and is the single most effective habit against digital eye strain.")
        }
        Section {
            heading: qsTr("Blink — really")
            body: qsTr("We normally blink about 15–20 times per minute, but in front of a screen this drops by more than half, which dries the eye surface. Make a habit of slow, complete blinks, especially when reading or gaming.")
        }
        Section {
            heading: qsTr("Screen distance and position")
            body: qsTr("Keep the screen 50–70 cm from your eyes, with its top edge at or slightly below eye level. Looking slightly downward exposes less eye surface and reduces dryness.")
        }
        Section {
            heading: qsTr("Lighting and brightness")
            body: qsTr("Match screen brightness to the room: the screen should not glow like a lamp in a dark room, nor look washed out under sunlight. Avoid light sources reflecting directly on the screen.")
        }
        Section {
            heading: qsTr("Signs of digital eye strain")
            body: qsTr("Burning or stinging eyes, blurred vision at the end of the day, headaches around the forehead, and neck or shoulder pain are typical signs. They usually improve quickly with regular breaks and proper screen setup.")
        }
        Section {
            heading: qsTr("When to see a doctor")
            body: qsTr("If you have persistent pain, double vision, sensitivity to light, or dryness that does not improve with breaks and artificial tears, see an ophthalmologist. This app builds healthy habits — it is not a medical device and does not replace professional advice.")
        }
        Item { height: 8 }
    }
}
```

- [ ] **Step 3: Build + manual verify** — settings opens, radios persist across restart, guide scrolls, back buttons pop.

- [ ] **Step 4: Commit** — `feat: settings view and in-app eye health guide`

---

### Task 12: FirstRunWizard

**Files:**
- Modify: `qml/FirstRunWizard.qml` (replace stub)

**Interfaces:**
- Consumes: `App.settings.*`, `App.setLanguage`, DurationPicker/AppRadio/AccentButton/GhostButton; `stackRef`, `homeComponent` set by Main.qml.

- [ ] **Step 1: Replace `qml/FirstRunWizard.qml`**

```qml
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import EyeHealth

Item {
    id: root
    property var stackRef
    property var homeComponent
    property int step: 0

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        StackLayout {
            Layout.fillWidth: true; Layout.fillHeight: true
            currentIndex: root.step

            // Step 0 — welcome + language
            ColumnLayout {
                spacing: 14
                Item { Layout.fillHeight: true }
                Text {
                    Layout.alignment: Qt.AlignHCenter
                    text: qsTr("Welcome to EyeHealth")
                    color: Theme.text
                    font.family: Theme.fontFamily; font.pixelSize: 20; font.weight: Font.DemiBold
                }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Regular short breaks protect your eyes. Let's set things up in three quick steps.")
                    color: Theme.textDim; horizontalAlignment: Text.AlignHCenter
                    font.family: Theme.fontFamily; font.pixelSize: 13; wrapMode: Text.Wrap
                }
                PillSelector {
                    Layout.alignment: Qt.AlignHCenter
                    model: [{ text: "English", value: "en" }, { text: "Türkçe", value: "tr" }]
                    currentValue: App.settings.language === ""
                                  ? (Qt.locale().name.startsWith("tr") ? "tr" : "en")
                                  : App.settings.language
                    onPicked: v => App.setLanguage(v)
                }
                Item { Layout.fillHeight: true }
            }

            // Step 1 — durations
            ColumnLayout {
                spacing: 18
                Text {
                    text: qsTr("How often do you want breaks?")
                    color: Theme.text
                    font.family: Theme.fontFamily; font.pixelSize: 16; font.weight: Font.DemiBold
                }
                DurationPicker {
                    Layout.fillWidth: true
                    label: qsTr("WORK DURATION")
                    presets: [
                        { text: qsTr("10 min"), value: 10 }, { text: qsTr("20 min"), value: 20 },
                        { text: qsTr("30 min"), value: 30 }, { text: qsTr("45 min"), value: 45 },
                        { text: qsTr("60 min"), value: 60 }
                    ]
                    currentValue: App.settings.workMinutes
                    customUnitSuffix: qsTr("minutes"); customMax: 240
                    onPicked: v => App.settings.workMinutes = v
                }
                DurationPicker {
                    Layout.fillWidth: true
                    label: qsTr("BREAK DURATION")
                    presets: [
                        { text: qsTr("20 sec"), value: 20 }, { text: qsTr("1 min"), value: 60 },
                        { text: qsTr("5 min"), value: 300 }
                    ]
                    currentValue: App.settings.breakSeconds
                    customUnitSuffix: qsTr("seconds"); customMax: 1800
                    onPicked: v => App.settings.breakSeconds = v
                }
                Item { Layout.fillHeight: true }
            }

            // Step 2 — fullscreen behavior
            ColumnLayout {
                spacing: 12
                Text {
                    Layout.fillWidth: true
                    text: qsTr("What should happen when you're in fullscreen — a game, movie or presentation?")
                    color: Theme.text; wrapMode: Text.Wrap
                    font.family: Theme.fontFamily; font.pixelSize: 16; font.weight: Font.DemiBold
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Postpone the break silently")
                    description: qsTr("The break waits until you leave fullscreen. No interruption at all.")
                    checked: App.settings.fullscreenBehavior === 0
                    onClicked: App.settings.fullscreenBehavior = 0
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Play a soft chime only")
                    description: qsTr("You hear a short sound when it's time, the break itself waits.")
                    checked: App.settings.fullscreenBehavior === 1
                    onClicked: App.settings.fullscreenBehavior = 1
                }
                AppRadio {
                    Layout.fillWidth: true
                    text: qsTr("Show the break anyway")
                    description: qsTr("The break overlay appears even over games and videos.")
                    checked: App.settings.fullscreenBehavior === 2
                    onClicked: App.settings.fullscreenBehavior = 2
                }
                Item { Layout.fillHeight: true }
            }
        }

        // dots
        Row {
            Layout.alignment: Qt.AlignHCenter
            spacing: 6
            Repeater {
                model: 3
                Rectangle {
                    required property int index
                    width: 8; height: 8; radius: 4
                    color: index === root.step ? Theme.accent : Theme.surface
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            GhostButton {
                text: qsTr("Back")
                visible: root.step > 0
                onClicked: root.step--
            }
            Item { Layout.fillWidth: true }
            AccentButton {
                text: root.step < 2 ? qsTr("Next") : qsTr("Start protecting my eyes")
                onClicked: {
                    if (root.step < 2) { root.step++; return }
                    App.settings.firstRunDone = true
                    root.stackRef.replace(root.homeComponent)
                }
            }
        }
    }
}
```

- [ ] **Step 2: Manual verify** — delete stored settings (`reg delete HKCU\Software\EyeHealth /f` — registry mode), launch: wizard shows, 3 steps navigate, finish lands on home, relaunch skips wizard.

- [ ] **Step 3: Commit** — `feat: three-step first-run wizard`

---

### Task 13: i18n — Turkish translation pipeline

**Files:**
- Create: `i18n/eyehealth_tr.ts` (generated), `i18n/eyehealth_tr.qm` (generated, committed), `tools/fill_tr.py`
- Modify: `CMakeLists.txt` (embed qm)

**Interfaces:**
- Produces: `:/i18n/eyehealth_tr.qm` consumed by `AppController::applyLanguage` (Task 7). CMake addition:

```cmake
qt_add_resources(EyeHealth "i18n" PREFIX "/i18n" BASE i18n FILES i18n/eyehealth_tr.qm)
```

- [ ] **Step 1: Generate the .ts catalog**

Run:
```powershell
C:\Qt\6.8.3\mingw_64\bin\lupdate.exe qml src -ts i18n\eyehealth_tr.ts -source-language en -target-language tr
```
Expected: reports N source texts found (roughly 60).

- [ ] **Step 2: Write `tools/fill_tr.py`** — fills `<translation>` from the table; prints any source string it has no entry for.

```python
import os, re, sys
import xml.etree.ElementTree as ET

TR = {
    # AppController
    "EyeHealth — next break in %1": "EyeHealth — sonraki mola: %1",
    "Open EyeHealth": "EyeHealth'i Aç",
    "Resume": "Devam Et",
    "Pause": "Duraklat",
    "Quit": "Çıkış",
    # HomeView
    "Break — look far away": "Mola — uzağa bak",
    "Paused": "Duraklatıldı",
    "Waiting for fullscreen app": "Tam ekran uygulama bekleniyor",
    "Until next break": "Sonraki molaya",
    "WORK DURATION": "ÇALIŞMA SÜRESİ",
    "BREAK DURATION": "MOLA SÜRESİ",
    "10 min": "10 dk", "20 min": "20 dk", "30 min": "30 dk",
    "45 min": "45 dk", "60 min": "60 dk",
    "20 sec": "20 sn", "1 min": "1 dk", "5 min": "5 dk",
    "minutes": "dakika", "seconds": "saniye",
    "Custom": "Özel",
    "Break now": "Şimdi mola ver",
    # BreakOverlay
    "Look at something at least 20 meters away": "En az 20 metre uzaktaki bir şeye bak",
    "Blink slowly 10 times to refresh your tear film.": "Gözyaşı filmini tazelemek için 10 kez yavaşça göz kırp.",
    "Roll your eyes gently in a full circle, both directions.": "Gözlerini iki yönde de nazikçe tam bir daire çizerek döndür.",
    "Focus on your fingertip, then on the farthest object you can see.": "Önce parmak ucuna, sonra görebildiğin en uzak nesneye odaklan.",
    "Close your eyes tightly for two seconds, then relax them.": "Gözlerini iki saniye sıkıca kapat, sonra gevşet.",
    "Stand up and stretch — your back needs breaks too.": "Ayağa kalk ve esne — sırtının da molaya ihtiyacı var.",
    "Skip break": "Molayı atla",
    "+5 minutes": "+5 dakika",
    # SettingsView
    "Settings": "Ayarlar",
    "LANGUAGE": "DİL",
    "WHEN A FULLSCREEN APP IS ACTIVE": "TAM EKRAN UYGULAMA AÇIKKEN",
    "Postpone the break silently": "Molayı sessizce ertele",
    "The break waits until you leave fullscreen. No interruption at all.": "Mola, tam ekrandan çıkana kadar bekler. Hiç rahatsız edilmezsin.",
    "Play a soft chime only": "Sadece kısa bir bildirim sesi çal",
    "You hear a short sound when it's time, the break itself waits.": "Vakit geldiğinde kısa bir ses duyarsın, molanın kendisi bekler.",
    "Show the break anyway": "Molayı yine de göster",
    "The break overlay appears even over games and videos.": "Mola ekranı oyunların ve videoların üzerinde de görünür.",
    "Chime when a break starts": "Mola başlarken ses çal",
    "Start with Windows": "Windows ile başlat",
    "Start minimized to tray": "Tepsiye küçültülmüş başlat",
    "👁  Eye Health Guide": "👁  Göz Sağlığı Rehberi",
    "EyeHealth v%1 — open source, MIT": "EyeHealth v%1 — açık kaynak, MIT",
    # GuideView
    "Eye Health Guide": "Göz Sağlığı Rehberi",
    "The 20-20-20 rule": "20-20-20 kuralı",
    "Every 20 minutes, look at something at least 20 feet (about 6 meters) away for at least 20 seconds. This relaxes the focusing muscle inside your eye and is the single most effective habit against digital eye strain.":
        "Her 20 dakikada bir, en az 20 fit (yaklaşık 6 metre) uzaktaki bir şeye en az 20 saniye bak. Bu, gözün içindeki odaklanma kasını gevşetir ve dijital göz yorgunluğuna karşı en etkili alışkanlıktır.",
    "Blink — really": "Göz kırp — gerçekten",
    "We normally blink about 15–20 times per minute, but in front of a screen this drops by more than half, which dries the eye surface. Make a habit of slow, complete blinks, especially when reading or gaming.":
        "Normalde dakikada 15–20 kez göz kırparız; ekran karşısında bu sayı yarıdan fazla düşer ve göz yüzeyi kurur. Özellikle okurken ve oyun oynarken yavaş ve tam göz kırpmayı alışkanlık edin.",
    "Screen distance and position": "Ekran mesafesi ve konumu",
    "Keep the screen 50–70 cm from your eyes, with its top edge at or slightly below eye level. Looking slightly downward exposes less eye surface and reduces dryness.":
        "Ekranı gözlerinden 50–70 cm uzakta, üst kenarı göz hizasında veya biraz altında tut. Hafif aşağı bakmak göz yüzeyini daha az açıkta bırakır ve kurumayı azaltır.",
    "Lighting and brightness": "Aydınlatma ve parlaklık",
    "Match screen brightness to the room: the screen should not glow like a lamp in a dark room, nor look washed out under sunlight. Avoid light sources reflecting directly on the screen.":
        "Ekran parlaklığını odaya göre ayarla: ekran karanlık odada lamba gibi parlamamalı, güneş ışığında da soluk görünmemeli. Işık kaynaklarının ekrana doğrudan yansımasından kaçın.",
    "Signs of digital eye strain": "Dijital göz yorgunluğu belirtileri",
    "Burning or stinging eyes, blurred vision at the end of the day, headaches around the forehead, and neck or shoulder pain are typical signs. They usually improve quickly with regular breaks and proper screen setup.":
        "Gözlerde yanma veya batma, gün sonunda bulanık görme, alın çevresinde baş ağrısı, boyun ve omuz ağrısı tipik belirtilerdir. Düzenli molalar ve doğru ekran düzeniyle genellikle hızla düzelirler.",
    "When to see a doctor": "Ne zaman doktora gitmeli",
    "If you have persistent pain, double vision, sensitivity to light, or dryness that does not improve with breaks and artificial tears, see an ophthalmologist. This app builds healthy habits — it is not a medical device and does not replace professional advice.":
        "Sürekli ağrı, çift görme, ışığa hassasiyet ya da molalara ve suni gözyaşına rağmen geçmeyen kuruluk varsa bir göz hekimine görün. Bu uygulama sağlıklı alışkanlıklar kazandırır — tıbbi bir cihaz değildir ve profesyonel tavsiyenin yerini tutmaz.",
    # FirstRunWizard
    "Welcome to EyeHealth": "EyeHealth'e Hoş Geldin",
    "Regular short breaks protect your eyes. Let's set things up in three quick steps.":
        "Düzenli kısa molalar gözlerini korur. Üç hızlı adımda her şeyi ayarlayalım.",
    "How often do you want breaks?": "Ne sıklıkla mola istersin?",
    "What should happen when you're in fullscreen — a game, movie or presentation?":
        "Tam ekrandayken — oyun, film veya sunum — ne olsun?",
    "Back": "Geri",
    "Next": "İleri",
    "Start protecting my eyes": "Gözlerimi korumaya başla",
}

path = os.path.join(os.path.dirname(__file__), "..", "i18n", "eyehealth_tr.ts")
tree = ET.parse(path)
missing = []
for msg in tree.getroot().iter("message"):
    src = msg.find("source").text or ""
    tr = msg.find("translation")
    if src in TR:
        tr.text = TR[src]
        tr.attrib.pop("type", None)
    else:
        missing.append(src)
tree.write(path, encoding="utf-8", xml_declaration=True)
if missing:
    print("UNTRANSLATED:"); [print(" -", m) for m in missing]; sys.exit(1)
print("all translated")
```

- [ ] **Step 3: Fill + compile + embed**

Run:
```powershell
& $py tools\fill_tr.py
C:\Qt\6.8.3\mingw_64\bin\lrelease.exe i18n\eyehealth_tr.ts -qm i18n\eyehealth_tr.qm
```
Expected: `all translated`, lrelease reports 0 untranslated. Add the `qt_add_resources` i18n block to CMake, rebuild.

If `fill_tr.py` prints UNTRANSLATED entries, add them to the TR table (matching the exact source string) and re-run — do not ship untranslated strings.

- [ ] **Step 4: Manual verify** — switch language in Settings: whole UI (including tray menu) flips instantly TR↔EN; restart keeps choice; with Windows locale tr-TR and no stored language the app starts in Turkish.

- [ ] **Step 5: Commit** — `feat: Turkish translation with fill script and embedded qm`

---

### Task 14: Packaging, docs, release polish

**Files:**
- Create: `packaging/make-portable.ps1`, `packaging/installer.iss`, `README.md`, `LICENSE`

**Interfaces:**
- Consumes: release build of `EyeHealth.exe`.
- Produces: `dist/EyeHealth-portable.zip`; `dist/EyeHealth-Setup-1.0.0.exe` (only if Inno Setup's ISCC.exe is installed — otherwise the script prints a skip notice; this is acceptable).

- [ ] **Step 1: Write `packaging/make-portable.ps1`**

```powershell
param(
    [string]$QtDir = "C:\Qt\6.8.3\mingw_64",
    [string]$MinGW = "C:\Qt\Tools\mingw1310_64\bin",
    [string]$CMake = "$env:LOCALAPPDATA\Programs\CLion\bin\cmake\win\x64\bin\cmake.exe",
    [string]$Ninja = "$env:LOCALAPPDATA\Programs\CLion\bin\ninja\win\x64\ninja.exe"
)
$ErrorActionPreference = "Stop"
$root  = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root "build-release"
$env:PATH = "$MinGW;$QtDir\bin;$env:PATH"

& $CMake -S $root -B $build -G Ninja -DCMAKE_BUILD_TYPE=Release `
    "-DCMAKE_PREFIX_PATH=$QtDir" "-DCMAKE_MAKE_PROGRAM=$Ninja" `
    "-DCMAKE_CXX_COMPILER=$MinGW\g++.exe"
& $CMake --build $build

$dist = Join-Path $root "dist\EyeHealth-portable"
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item (Join-Path $build "EyeHealth.exe") $dist

& "$QtDir\bin\windeployqt.exe" --release --qmldir (Join-Path $root "qml") (Join-Path $dist "EyeHealth.exe")

New-Item -ItemType File -Force (Join-Path $dist "portable") | Out-Null
Compress-Archive -Path "$dist\*" -DestinationPath (Join-Path $root "dist\EyeHealth-portable.zip") -Force
Write-Host "portable zip ready: dist\EyeHealth-portable.zip"

$iscc = "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
if (Test-Path $iscc) {
    & $iscc (Join-Path $PSScriptRoot "installer.iss")
    Write-Host "installer ready: dist\EyeHealth-Setup-1.0.0.exe"
} else {
    Write-Host "Inno Setup not found - skipped installer (install from jrsoftware.org and rerun)."
}
```

- [ ] **Step 2: Write `packaging/installer.iss`**

```iss
#define MyAppName "EyeHealth"
#define MyAppVersion "1.0.0"
#define MyAppExeName "EyeHealth.exe"

[Setup]
AppId={{7E64C08B-5A11-4C6F-9B7A-EYEHEALTH10}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
DefaultDirName={autopf}\{#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=EyeHealth-Setup-{#MyAppVersion}
SetupIconFile=..\resources\app.ico
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"

[Tasks]
Name: "autostart"; Description: "{cm:AutoStartProgram,{#MyAppName}}"; Flags: unchecked

[Files]
Source: "..\dist\EyeHealth-portable\*"; Excludes: "portable,EyeHealth.ini"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"

[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "EyeHealth"; ValueData: """{app}\{#MyAppExeName}"" --minimized"; Tasks: autostart; Flags: uninsdeletevalue

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
```

Note: the AppId GUID above is not a valid GUID — generate a real one with `[guid]::NewGuid()` and paste it.

- [ ] **Step 3: Write `LICENSE`** (MIT, year 2026, holder "EyeHealth contributors") and `README.md`:

````markdown
# EyeHealth 👁

A minimalist, native eye-care break reminder for Windows. Built with Qt 6 (C++/QML) — fast, tiny, and out of your way. Follows the 20-20-20 rule with a JetBrains-inspired dark UI.

**English · Türkçe aşağıda ↓**

## Features

- ⏱ **Custom work & break durations** — presets or any custom value
- 🖥 **Fullscreen awareness** — when you're gaming, watching or presenting, choose: postpone silently, play a soft chime only, or show the break anyway
- 🌒 **Full-screen break overlay** on every monitor, with skip and +5 min
- 🔔 System tray, autostart, start-minimized
- 🌍 English & Turkish, switchable live
- 👁 Built-in eye health guide
- ⚡ Native C++ — ~30 MB RAM, no Electron

## Install

- **Installer:** grab `EyeHealth-Setup-x.y.z.exe` from Releases
- **Portable:** grab `EyeHealth-portable.zip`, unzip anywhere, run `EyeHealth.exe` (settings stay in the folder)

## Build from source

```powershell
# Qt 6.8 (mingw_64) + MinGW 13.1, e.g. via aqtinstall
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/mingw_64
cmake --build build
ctest --test-dir build
```

Packaging: `powershell packaging\make-portable.ps1`

---

## Türkçe

Windows için minimalist, yerel (native) göz sağlığı mola hatırlatıcısı. Qt 6 (C++/QML) ile yazıldı — hızlı, küçük ve işinize karışmaz. 20-20-20 kuralını uygular.

### Özellikler

- ⏱ **Özelleştirilebilir çalışma ve mola süreleri**
- 🖥 **Tam ekran algılama** — oyun, film veya sunumdayken: sessizce ertele, sadece kısa bir ses çal ya da molayı yine de göster
- 🌒 Tüm monitörlerde tam ekran mola perdesi, atla ve +5 dk
- 🔔 Sistem tepsisi, Windows ile başlatma, küçültülmüş başlatma
- 🌍 Türkçe ve İngilizce, anında değiştirilebilir
- 👁 Uygulama içi göz sağlığı rehberi
- ⚡ Yerel C++ — ~30 MB RAM, Electron yok

### Kurulum

- **Kurulum paketi:** Releases sayfasından `EyeHealth-Setup-x.y.z.exe`
- **Taşınabilir:** `EyeHealth-portable.zip` — istediğiniz yere açın, `EyeHealth.exe` çalıştırın (ayarlar klasörde kalır)

## License

MIT
````

- [ ] **Step 4: Run packaging, verify portable**

Run: `powershell -ExecutionPolicy Bypass packaging\make-portable.ps1`
Expected: zip created; run `dist\EyeHealth-portable\EyeHealth.exe --selftest` → exit 0; confirm `EyeHealth.ini` appears next to exe after changing a setting (portable mode active).

- [ ] **Step 5: Final full check** — `ctest --test-dir build` all pass; launch app, walk wizard, trigger break, switch language.

- [ ] **Step 6: Commit** — `docs: packaging scripts, bilingual README and MIT license`

---

## Self-Review Notes

- Spec coverage: durations ✓ (T9/T12), rest selection ✓, fullscreen 3 behaviors ✓ (T5/T11/T12), first-run wizard ✓ (T12), in-app guide ✓ (T11), TR/EN live switch ✓ (T7/T13), tray ✓ (T7), overlay all monitors ✓ (T10), installer+portable ✓ (T14), tests ✓ (T4/T5), sleep handling ✓ (T5), autostart ✓ (T7/T14).
- Type consistency: `AppSettings` property names match QML usage (`workMinutes`, `breakSeconds`, `fullscreenBehavior`...); `BreakScheduler` enums cast from `int fullscreenBehavior`; `App` invokable names consistent across QML files.
- Known risk points called out inline: PillSelector delegate scoping, qt_add_translations avoided in favor of manual lupdate/lrelease, Inno GUID placeholder, ninja path to verify in Task 1.
