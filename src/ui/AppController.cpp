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
    auto syncWork = [this] { m_scheduler.setWorkDuration(m_settings.workMinutes() * 60); };
    auto syncBreak = [this] { m_scheduler.setBreakDuration(m_settings.breakSeconds()); };
    auto syncFb = [this] {
        m_scheduler.setBehavior(
            static_cast<BreakScheduler::FullscreenBehavior>(m_settings.fullscreenBehavior()));
    };
    connect(&m_settings, &AppSettings::workMinutesChanged, this, syncWork);
    connect(&m_settings, &AppSettings::breakSecondsChanged, this, syncBreak);
    connect(&m_settings, &AppSettings::fullscreenBehaviorChanged, this, syncFb);
    connect(&m_settings, &AppSettings::startWithWindowsChanged, this, [this] { applyAutostart(); });
    syncWork();
    syncBreak();
    syncFb();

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
    retranslateTray();
}
void AppController::breakNow() { m_scheduler.beginBreakNow(); }
void AppController::skipBreak() { m_scheduler.skipBreak(); }
void AppController::postponeBreak() { m_scheduler.postpone(300); }
void AppController::quitApp() { QCoreApplication::quit(); }

QString AppController::formatTime(int seconds) const {
    const int m = seconds / 60, s = seconds % 60;
    return QStringLiteral("%1:%2").arg(m, 2, 10, QLatin1Char('0')).arg(s, 2, 10, QLatin1Char('0'));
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
    if (m_engine) m_engine->retranslate();
    retranslateTray();
}

void AppController::setupTray() {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) return;
    m_tray = new QSystemTrayIcon(QIcon(QStringLiteral(":/icons/eye.svg")), this);
    m_trayMenu = new QMenu;
    m_actShow = m_trayMenu->addAction(QString(), this, [this] { emit showWindowRequested(); });
    m_actPause = m_trayMenu->addAction(QString(), this, [this] { togglePause(); });
    m_trayMenu->addSeparator();
    m_actQuit = m_trayMenu->addAction(QString(), this, [this] { quitApp(); });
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
