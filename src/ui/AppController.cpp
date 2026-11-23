#include "AppController.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QJSEngine>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QSettings>
#include <algorithm>
#include <windows.h>
#include <mmsystem.h>
#include "platform/win/WinFullscreenDetector.h"
#include "platform/win/WinTrayIcon.h"

namespace {
AppController *s_appInstance = nullptr;
}

void AppController::setInstance(AppController *instance) {
    s_appInstance = instance;
}

AppController *AppController::create(QQmlEngine *, QJSEngine *) {
    Q_ASSERT(s_appInstance != nullptr);
    QJSEngine::setObjectOwnership(s_appInstance, QJSEngine::CppOwnership);
    return s_appInstance;
}

AppController::AppController(QObject *parent)
    : QObject(parent),
      m_detector(std::make_unique<WinFullscreenDetector>()) {

    m_unloadTimer.setSingleShot(true);
    m_unloadTimer.setInterval(15'000);
    connect(&m_unloadTimer, &QTimer::timeout, this, &AppController::unloadUiIfIdle);

    const QStringList args = QCoreApplication::arguments();
    m_startHidden = args.contains(QStringLiteral("--minimized"))
                    || (m_settings.startMinimized() && m_settings.firstRunDone());

    // settings -> scheduler
    auto syncWork = [this] {
        m_scheduler.setWorkDuration(m_settings.workMinutes() * 60);
        emit progressChanged();
    };
    auto syncBreak = [this] {
        m_scheduler.setBreakDuration(m_settings.breakSeconds());
        emit progressChanged();
    };
    auto syncFb = [this] {
        m_scheduler.setBehavior(
            static_cast<BreakScheduler::FullscreenBehavior>(m_settings.fullscreenBehavior()));
    };
    auto syncIdle = [this] {
        m_scheduler.setIdleThresholdSeconds(
            m_settings.idleResetEnabled() ? m_settings.idleThresholdMinutes() * 60 : 0);
    };
    auto syncExcluded = [this] {
        const QStringList list = m_settings.excludedApps().split(
            QRegularExpression(QStringLiteral("[,;\\n]")), Qt::SkipEmptyParts);
        m_detector->setExcludedProcesses(list);
    };
    auto syncPreBreak = [this] {
        m_scheduler.setPreBreakWarningSeconds(m_settings.preBreakNoticeEnabled() ? 15 : 0);
    };
    connect(&m_settings, &AppSettings::workMinutesChanged, this, syncWork);
    connect(&m_settings, &AppSettings::breakSecondsChanged, this, syncBreak);
    connect(&m_settings, &AppSettings::fullscreenBehaviorChanged, this, syncFb);
    connect(&m_settings, &AppSettings::idleResetEnabledChanged, this, syncIdle);
    connect(&m_settings, &AppSettings::idleThresholdMinutesChanged, this, syncIdle);
    connect(&m_settings, &AppSettings::excludedAppsChanged, this, syncExcluded);
    connect(&m_settings, &AppSettings::preBreakNoticeEnabledChanged, this, syncPreBreak);
    connect(&m_settings, &AppSettings::startWithWindowsChanged, this, [this] { applyAutostart(); });
    connect(&m_settings, &AppSettings::firstRunDoneChanged, this, [this] {
        if (m_settings.firstRunDone())
            m_scheduler.start();
    });
    syncWork();
    syncBreak();
    syncFb();
    syncIdle();
    syncExcluded();
    syncPreBreak();

    m_scheduler.setFullscreenCheck([this] { return m_detector->isFullscreenAppActive(); });
    m_scheduler.setIdleSecondsCheck(&WinTrayIcon::systemIdleSeconds);

    connect(&m_scheduler, &BreakScheduler::remainingChanged, this, [this] {
        emit remainingChanged();
        emit progressChanged();
        updateTrayTooltip();
    });
    connect(&m_scheduler, &BreakScheduler::stateChanged, this, [this] {
        if (onBreak())
            ensureUiLoaded(false);
        emit stateChanged();
        emit progressChanged();
        retranslateTray();
        if (!onBreak())
            scheduleUiUnloadIfIdle();
    });
    connect(&m_scheduler, &BreakScheduler::preBreakWarningChanged, this, [this] {
        if (preBreakWarning())
            ensureUiLoaded(false);
        emit preBreakWarningChanged();
        if (!preBreakWarning())
            scheduleUiUnloadIfIdle();
    });
    connect(&m_scheduler, &BreakScheduler::breakCompleted, this, [this] {
        m_settings.recordCompletedBreak();
    });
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
    syncAutostartOnStartup();

    if (m_settings.firstRunDone() || args.contains(QStringLiteral("--test-break")))
        m_scheduler.start();
}

AppController::~AppController() {
    m_unloadTimer.stop();
    m_engine.reset();
    // Stop any async sound playback before m_chimeWav is destroyed.
    PlaySoundW(nullptr, nullptr, 0);
}

bool AppController::ensureUiLoaded(bool showMainWindow) {
    m_unloadTimer.stop();
    if (m_engine)
        return true;
    m_showMainOnLoad = showMainWindow;
    auto engine = std::make_unique<QQmlApplicationEngine>();
    engine->loadFromModule(QStringLiteral("EyeHealth"), QStringLiteral("Main"));
    if (engine->rootObjects().isEmpty())
        return false;
    m_engine = std::move(engine);
    return true;
}

void AppController::trimWorkingSet() const {
    SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

void AppController::setMainWindowVisible(bool visible) {
    m_mainWindowVisible = visible;
    if (visible)
        m_unloadTimer.stop();
    else
        scheduleUiUnloadIfIdle();
}

void AppController::requestShowWindow() {
    if (!m_engine) {
        ensureUiLoaded(true);
        return;
    }
    m_unloadTimer.stop();
    emit showWindowRequested();
}

void AppController::scheduleUiUnloadIfIdle() {
    if (!m_engine || m_quitting) return;
    if (!m_mainWindowVisible && !onBreak() && !preBreakWarning())
        m_unloadTimer.start();
}

void AppController::unloadUiIfIdle() {
    if (!m_engine || m_quitting) return;
    if (m_mainWindowVisible || onBreak() || preBreakWarning()) return;
    m_engine.reset();
    trimWorkingSet();
}

double AppController::progress() const {
    const int total = m_scheduler.phaseTotalSeconds();
    if (total <= 0) return 0.0;
    const double raw = 1.0 - static_cast<double>(m_scheduler.remainingSeconds()) / total;
    return std::clamp(raw, 0.0, 1.0);
}

QString AppController::appVersion() const { return QCoreApplication::applicationVersion(); }

QString AppController::testView() const {
    const auto args = QCoreApplication::arguments();
    for (const QString &a : args)
        if (a.startsWith(QStringLiteral("--test-view=")))
            return a.mid(12);
    return {};
}

void AppController::togglePause() {
    if (paused()) m_scheduler.resume();
    else m_scheduler.pause();
}
void AppController::breakNow() { m_scheduler.beginBreakNow(); }
void AppController::skipBreak() {
    if (onBreak() && m_settings.strictMode()) return;
    m_scheduler.skipBreak();
}
void AppController::postponeBreak() {
    if (onBreak() && m_settings.strictMode()) return;
    m_scheduler.postpone(300);
}
void AppController::quitApp() {
    m_unloadTimer.stop();
    if (!m_quitting) {
        m_quitting = true;
        emit quittingChanged();
    }
    QTimer::singleShot(0, this, [this] {
        m_engine.reset();
        QCoreApplication::quit();
    });
}

QString AppController::formatTime(int seconds) const {
    seconds = std::max(0, seconds);
    const int m = seconds / 60, s = seconds % 60;
    return QStringLiteral("%1:%2").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
}

void AppController::releaseWindowResources(QQuickWindow *window) const {
    if (!window) return;
    QTimer::singleShot(0, window, [window] {
        if (!window->isVisible())
            window->releaseResources();
    });
}

void AppController::setLanguage(const QString &code) { applyLanguage(code, true); }

void AppController::applyLanguage(const QString &code, bool persist) {
    if (m_langInEffect == code) {
        if (persist) m_settings.setLanguage(code);
        return;
    }
    qApp->removeTranslator(&m_translator);
    if (code != QLatin1String("en")) {
        if (m_translator.load(QStringLiteral(":/i18n/eyehealth_%1.qm").arg(code)))
            qApp->installTranslator(&m_translator);
    }
    m_langInEffect = code;
    if (persist) m_settings.setLanguage(code);
    emit languageChanged();
    if (m_engine) m_engine->retranslate();
    retranslateTray();
}

void AppController::setupTray() {
    m_tray = new WinTrayIcon(this);
    if (!m_tray->isValid()) {
        delete m_tray;
        m_tray = nullptr;
        return;
    }
    connect(m_tray, &WinTrayIcon::showRequested, this, &AppController::requestShowWindow);
    connect(m_tray, &WinTrayIcon::pauseToggled, this, &AppController::togglePause);
    connect(m_tray, &WinTrayIcon::quitRequested, this, &AppController::quitApp);
    connect(m_tray, &WinTrayIcon::sessionLocked, &m_scheduler, &BreakScheduler::onSessionLocked);
    connect(m_tray, &WinTrayIcon::sessionUnlocked, &m_scheduler, &BreakScheduler::onSessionUnlocked);
    connect(m_tray, &WinTrayIcon::systemResumed, &m_scheduler, &BreakScheduler::onSystemResumed);
    retranslateTray();
}

void AppController::retranslateTray() {
    if (!m_tray) return;
    m_tray->setMenuLabels(tr("Open EyeHealth"),
                          paused() ? tr("Resume") : tr("Pause"),
                          tr("Quit"));
    updateTrayTooltip();
}

void AppController::updateTrayTooltip() {
    if (!m_tray) return;
    QString tip;
    switch (m_scheduler.state()) {
    case BreakScheduler::State::Paused:
        tip = tr("EyeHealth — paused");
        break;
    case BreakScheduler::State::OnBreak:
        tip = tr("EyeHealth — break (%1)").arg(formatTime(remainingSeconds()));
        break;
    case BreakScheduler::State::Suppressed:
        tip = tr("EyeHealth — waiting for fullscreen app");
        break;
    case BreakScheduler::State::Working: {
        const int rem = remainingSeconds();
        if (rem >= 60) {
            const int mins = (rem + 59) / 60;
            tip = tr("EyeHealth — next break in %1 min").arg(mins);
        } else {
            tip = tr("EyeHealth — next break in %1").arg(formatTime(rem));
        }
        break;
    }
    }
    if (tip == m_lastTooltip) return;
    m_lastTooltip = tip;
    m_tray->setToolTip(tip);
}

void AppController::playChime() {
    if (m_chimeWav.isEmpty()) {
        QFile f(QStringLiteral(":/sounds/chime.wav"));
        if (f.open(QIODevice::ReadOnly)) m_chimeWav = f.readAll();
    }
    if (!m_chimeWav.isEmpty())
        PlaySoundW(reinterpret_cast<LPCWSTR>(m_chimeWav.constData()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void AppController::syncAutostartOnStartup() {
    if (AppSettings::isPortable()) return;
    if (!m_settings.hasStartWithWindowsSetting()) {
        QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                      QSettings::NativeFormat);
        if (run.contains(QStringLiteral("EyeHealth"))) {
            // Preserve the Run entry created by the installer on first launch.
            m_settings.setStartWithWindows(true);
            return;
        }
    }
    applyAutostart();
}

void AppController::applyAutostart() {
    if (AppSettings::isPortable()) return;
    QSettings run(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                  QSettings::NativeFormat);
    const QString key = QStringLiteral("EyeHealth");
    if (m_settings.startWithWindows()) {
        const QString cmd = QLatin1Char('"')
                            + QDir::toNativeSeparators(QCoreApplication::applicationFilePath())
                            + QStringLiteral("\" --minimized");
        if (run.value(key).toString() != cmd)
            run.setValue(key, cmd);
    } else if (run.contains(key)) {
        run.remove(key);
    }
}
