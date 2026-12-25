#include "AppController.h"
#include <QCoreApplication>
#include <QGuiApplication>
#include <QJSEngine>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QScreen>
#include <QTimer>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QLocale>
#include <QRegularExpression>
#include <QSettings>
#include <algorithm>
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellapi.h>
#include "core/DayPlan.h"
#include "core/ReleaseVersion.h"
#include "platform/win/WinFullscreenDetector.h"
#include "platform/win/WinMeetingDetector.h"
#include "platform/win/WinTrayIcon.h"
#include "platform/win/WinUpdateChecker.h"

namespace {
AppController *s_appInstance = nullptr;

constexpr int kBlinkReminderMs = 6'000;
constexpr int kWaterReminderMs = 10'000;
constexpr int kReminderGapSec = 20;       // no reminder this close to a break
constexpr int kReminderRetrySec = 10;     // while a fullscreen app or a call holds it back
constexpr int kUpdateIntervalHours = 24;
constexpr int kUpdateRetryHours = 1;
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
    auto syncLongBreak = [this] {
        m_scheduler.setLongBreak(m_settings.longBreakEnabled() ? m_settings.longBreakEvery() : 0,
                                 m_settings.longBreakMinutes() * 60);
    };
    connect(&m_settings, &AppSettings::workMinutesChanged, this, syncWork);
    connect(&m_settings, &AppSettings::breakSecondsChanged, this, syncBreak);
    connect(&m_settings, &AppSettings::fullscreenBehaviorChanged, this, syncFb);
    connect(&m_settings, &AppSettings::idleResetEnabledChanged, this, syncIdle);
    connect(&m_settings, &AppSettings::idleThresholdMinutesChanged, this, syncIdle);
    connect(&m_settings, &AppSettings::excludedAppsChanged, this, syncExcluded);
    connect(&m_settings, &AppSettings::preBreakNoticeEnabledChanged, this, syncPreBreak);
    connect(&m_settings, &AppSettings::longBreakEnabledChanged, this, syncLongBreak);
    connect(&m_settings, &AppSettings::longBreakEveryChanged, this, syncLongBreak);
    connect(&m_settings, &AppSettings::longBreakMinutesChanged, this, syncLongBreak);
    connect(&m_settings, &AppSettings::hotkeysEnabledChanged, this, &AppController::syncHotkeys);
    connect(&m_settings, &AppSettings::startWithWindowsChanged, this, [this] { applyAutostart(); });
    connect(&m_settings, &AppSettings::firstRunDoneChanged, this, [this] {
        if (!m_settings.firstRunDone()) return;
        syncWorkHours();
        m_scheduler.start();
    });

    auto syncReminders = [this] {
        m_blink.setInterval(m_settings.blinkEnabled() ? m_settings.blinkMinutes() * 60 : 0);
        m_water.setInterval(m_settings.waterEnabled() ? m_settings.waterMinutes() * 60 : 0);
    };
    connect(&m_settings, &AppSettings::blinkEnabledChanged, this, syncReminders);
    connect(&m_settings, &AppSettings::blinkMinutesChanged, this, syncReminders);
    connect(&m_settings, &AppSettings::waterEnabledChanged, this, syncReminders);
    connect(&m_settings, &AppSettings::waterMinutesChanged, this, syncReminders);
    for (auto signal : {&AppSettings::themeChanged, &AppSettings::autoThemeChanged, &AppSettings::dayThemeChanged,
                        &AppSettings::nightThemeChanged, &AppSettings::dayStartChanged, &AppSettings::nightStartChanged})
        connect(&m_settings, signal, this, &AppController::syncTheme);
    for (auto signal : {&AppSettings::workHoursEnabledChanged, &AppSettings::workDaysChanged,
                        &AppSettings::workDayStartChanged, &AppSettings::workDayEndChanged})
        connect(&m_settings, signal, this, &AppController::syncWorkHours);
    connect(&m_settings, &AppSettings::profileChanged, this, &AppController::retranslateTray);
    connect(&m_settings, &AppSettings::trayMinutesChanged, this, &AppController::updateTrayTooltip);
    connect(&m_settings, &AppSettings::updateCheckChanged, this, [this] {
        if (m_settings.updateCheck()) checkForUpdates();
    });
    syncWork();
    syncBreak();
    syncFb();
    syncIdle();
    syncExcluded();
    syncPreBreak();
    syncLongBreak();
    syncReminders();
    syncTheme();
    syncWorkHours();

    m_reminderTimer.setSingleShot(true);
    connect(&m_reminderTimer, &QTimer::timeout, this, &AppController::dismissReminder);
    m_minuteTimer.setInterval(30'000);
    m_minuteTimer.setTimerType(Qt::VeryCoarseTimer);
    connect(&m_minuteTimer, &QTimer::timeout, this, &AppController::onMinute);
    m_minuteTimer.start();

    if (ReleaseVersion::isNewer(m_settings.latestVersion(), appVersion())) m_updateState = UpdateAvailable;
    else if (m_settings.lastUpdateCheck().isValid()) m_updateState = UpToDate;

    m_scheduler.setBusyCheck([this] {
        return m_settings.meetingHold() && !WinMeetingDetector::activeApp().isEmpty();
    });
    connect(&m_scheduler, &BreakScheduler::workSecondsElapsed, this, &AppController::advanceReminders);

    m_scheduler.setFullscreenCheck([this] { return m_detector->isFullscreenAppActive(); });
    m_scheduler.setIdleSecondsCheck(&WinTrayIcon::systemIdleSeconds);

    connect(&m_scheduler, &BreakScheduler::remainingChanged, this, [this] {
        emit remainingChanged();
        emit progressChanged();
        updateTrayTooltip();
    });
    connect(&m_scheduler, &BreakScheduler::longBreakProgressChanged,
            this, &AppController::longBreakProgressChanged);
    connect(&m_scheduler, &BreakScheduler::stateChanged, this, [this] {
        if (!paused())
            m_settings.setPausedUntil({});
        if (onBreak()) {
            setReminder({});
            m_blink.reset(); // the eyes rest during the break anyway
            ensureUiLoaded(false);
        }
        emit stateChanged();
        emit progressChanged();
        retranslateTray();
        if (!onBreak())
            scheduleUiUnloadIfIdle();
    });
    connect(&m_scheduler, &BreakScheduler::preBreakWarningChanged, this, [this] {
        if (preBreakWarning()) {
            setReminder({}); // both sit in the same corner
            ensureUiLoaded(false);
        }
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
    syncHotkeys();
    syncAutostartOnStartup();

    if (m_settings.firstRunDone() || args.contains(QStringLiteral("--test-break"))) {
        const QDateTime pausedUntil = m_settings.pausedUntil();
        m_scheduler.start();
        restoreTimedPause(pausedUntil);
    }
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
    if (visible) {
        m_unloadTimer.stop();
        refreshStatsAfterMidnight();
    } else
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

bool AppController::uiBusy() const {
    return m_mainWindowVisible || onBreak() || preBreakWarning() || !m_reminder.isEmpty();
}

void AppController::scheduleUiUnloadIfIdle() {
    if (!m_engine || m_quitting) return;
    if (!uiBusy())
        m_unloadTimer.start();
}

void AppController::unloadUiIfIdle() {
    if (!m_engine || m_quitting) return;
    if (uiBusy()) return;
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
    else if (canPause()) m_scheduler.pause();
}
void AppController::pauseFor(int minutes) { pauseForSeconds(minutes * 60); }
void AppController::pauseUntilTomorrow() {
    pauseForSeconds(BreakScheduler::secondsUntilMorning(QDateTime::currentDateTime()));
}
void AppController::pauseForSeconds(int seconds) {
    if (seconds <= 0 || !canPause()) return;
    m_scheduler.pauseFor(seconds);
    m_settings.setPausedUntil(QDateTime::currentDateTime().addSecs(seconds));
    emit stateChanged(); // the end time is known only now, or an existing pause was extended
    retranslateTray();
}
void AppController::restoreTimedPause(const QDateTime &until) {
    if (until.isValid() && until > QDateTime::currentDateTime())
        pauseForSeconds(static_cast<int>(QDateTime::currentDateTime().secsTo(until)));
}
QString AppController::pausedUntilText() const {
    if (!m_scheduler.timedPauseActive()) return {};
    const QDateTime until = m_settings.pausedUntil();
    if (!until.isValid()) return {};
    const QString time = until.toString(QStringLiteral("HH:mm"));
    return until.date() == QDate::currentDate() ? time : tr("tomorrow %1").arg(time);
}
void AppController::onMinute() {
    refreshStatsAfterMidnight();
    syncTheme();
    syncWorkHours();
    if (m_settings.updateCheck()) {
        const QDateTime now = QDateTime::currentDateTime();
        const QDateTime last = m_settings.lastUpdateCheck();
        // A check dated in the future means the clock was set back, so it does not count.
        const bool due = !last.isValid() || last > now || last.addSecs(kUpdateIntervalHours * 3600) <= now;
        if (due && (!m_nextUpdateCheck.isValid() || m_nextUpdateCheck <= now))
            checkForUpdates();
    }
}

void AppController::syncTheme() {
    QString theme = m_settings.theme();
    if (m_settings.autoTheme() == AppSettings::FollowWindows) {
        theme = WinTrayIcon::appsUseDarkTheme() ? m_settings.nightTheme() : m_settings.dayTheme();
    } else if (m_settings.autoTheme() == AppSettings::FollowClock) {
        const QTime now = QTime::currentTime();
        const bool day = DayPlan::contains(m_settings.dayStart(), m_settings.nightStart(), now.hour() * 60 + now.minute());
        theme = day ? m_settings.dayTheme() : m_settings.nightTheme();
    }
    if (m_activeTheme == theme) return;
    m_activeTheme = theme;
    emit activeThemeChanged();
}

void AppController::syncWorkHours() {
    if (!m_settings.firstRunDone()) return; // nothing counts before the first-run wizard is finished
    m_scheduler.setOffHours(m_settings.workHoursEnabled()
                            && !DayPlan::isWorkTime(QDateTime::currentDateTime(), m_settings.workDays(),
                                                    m_settings.workDayStart(), m_settings.workDayEnd()));
}

void AppController::advanceReminders(int seconds) {
    m_blink.advance(seconds);
    m_water.advance(seconds);
    if (!m_blink.due() && !m_water.due()) return;
    if (!m_reminder.isEmpty() || preBreakWarning() || remainingSeconds() <= kReminderGapSec) return;
    if (m_reminderHoldSec > 0) {
        m_reminderHoldSec -= seconds;
        return;
    }
    if (m_scheduler.holdBreak()) {
        m_reminderHoldSec = kReminderRetrySec;
        return;
    }
    const bool water = m_water.due();
    (water ? m_water : m_blink).reset();
    setReminder(water ? QStringLiteral("water") : QStringLiteral("blink"));
    m_reminderTimer.start(water ? kWaterReminderMs : kBlinkReminderMs);
}

void AppController::setReminder(const QString &kind) {
    if (m_reminder == kind) return;
    m_reminder = kind;
    if (kind.isEmpty()) m_reminderTimer.stop();
    else ensureUiLoaded(false);
    emit reminderChanged();
    if (kind.isEmpty()) scheduleUiUnloadIfIdle();
}

QString AppController::profileName(const QString &id) const {
    if (id == QLatin1String("code")) return tr("Code");
    if (id == QLatin1String("game")) return tr("Game");
    if (id == QLatin1String("read")) return tr("Reading");
    return tr("General");
}

QVariantList AppController::profiles() const {
    QVariantList list;
    for (const QString &id : AppSettings::profileIds())
        list.append(QVariantMap{{QStringLiteral("text"), profileName(id)}, {QStringLiteral("value"), id}});
    return list;
}

QString AppController::latestVersion() const {
    return ReleaseVersion::parse(m_settings.latestVersion()).toString();
}

void AppController::setUpdateState(UpdateState state) {
    m_updateState = state;
    emit updateStateChanged();
}

void AppController::checkForUpdates() {
    if (m_updateState == Checking) return;
    m_nextUpdateCheck = QDateTime::currentDateTime().addSecs(kUpdateRetryHours * 3600);
    if (!m_updateChecker) {
        m_updateChecker = new WinUpdateChecker(this);
        connect(m_updateChecker, &WinUpdateChecker::finished, this, &AppController::onUpdateChecked);
    }
    setUpdateState(Checking);
    m_updateChecker->check();
}

void AppController::onUpdateChecked(const QString &tag) {
    if (!m_engine) trimWorkingSet(); // the network libraries are not needed again until tomorrow
    if (ReleaseVersion::parse(tag).isNull()) {
        setUpdateState(CheckFailed);
        return;
    }
    const bool alreadyTold = m_settings.latestVersion() == tag;
    m_settings.setLastUpdateCheck(QDateTime::currentDateTime());
    m_settings.setLatestVersion(tag);
    const bool newer = ReleaseVersion::isNewer(tag, appVersion());
    setUpdateState(newer ? UpdateAvailable : UpToDate);
    // The settings page shows it as well, so one notification per version is enough.
    if (newer && !alreadyTold && !m_mainWindowVisible && m_tray)
        m_tray->showNotification(tr("EyeHealth %1 is available").arg(latestVersion()));
}

void AppController::openReleasePage() const {
    ShellExecuteW(nullptr, L"open", L"https://github.com/Layellie/EyeHealth/releases/latest", nullptr, nullptr, SW_SHOWNORMAL);
}

// The dialog runs its own message loop. Starting it from the event loop instead of from QML keeps the
// QML engine free to go away meanwhile, e.g. when the user quits from the tray.
void AppController::chooseChimeFile() {
    if (m_choosingChime) return;
    m_choosingChime = true;
    QTimer::singleShot(0, this, [this] {
        const QWindow *owner = QGuiApplication::focusWindow();
        const std::wstring title = tr("Choose a break sound").toStdWString();
        std::wstring filter = tr("WAV sounds").toStdWString();
        filter.append(1, L'\0').append(L"*.wav").append(2, L'\0');
        wchar_t path[2048] = L"";
        OPENFILENAMEW dialog{};
        dialog.lStructSize = sizeof(dialog);
        dialog.hwndOwner = owner ? reinterpret_cast<HWND>(owner->winId()) : nullptr;
        dialog.lpstrFilter = filter.c_str();
        dialog.lpstrFile = path;
        dialog.nMaxFile = static_cast<DWORD>(std::size(path));
        dialog.lpstrTitle = title.c_str();
        dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
        if (GetOpenFileNameW(&dialog)) {
            m_settings.setChimeFile(QDir::fromNativeSeparators(QString::fromWCharArray(path)));
            playChime();
        }
        m_choosingChime = false;
    });
}

void AppController::refreshStatsAfterMidnight() {
    const QDate today = QDate::currentDate();
    if (m_statsDay == today) return;
    m_statsDay = today;
    m_settings.refreshStats();
}
QPoint AppController::cornerPosition(const QSize &size, int margin) const {
    const QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) return {};
    const QRect area = screen->availableGeometry();
    return {area.x() + area.width() - size.width() - margin,
            area.y() + area.height() - size.height() - margin};
}
QPoint AppController::visiblePosition(const QPoint &pos, const QSize &size, int margin) const {
    const auto screens = QGuiApplication::screens();
    const bool visible = pos != QPoint(-1, -1) // never placed by the user
        && std::any_of(screens.cbegin(), screens.cend(), [&](const QScreen *s) {
               return s->availableGeometry().contains(QRect(pos, size));
           });
    return visible ? pos : cornerPosition(size, margin);
}
void AppController::syncHotkeys() {
    const bool wanted = m_settings.hotkeysEnabled();
    const bool ok = m_tray && m_tray->setHotkeysEnabled(wanted);
    const bool failed = wanted && !ok;
    if (m_hotkeysFailed == failed) return;
    m_hotkeysFailed = failed;
    emit hotkeysFailedChanged();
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
    connect(m_tray, &WinTrayIcon::breakRequested, this, &AppController::breakNow);
    connect(m_tray, &WinTrayIcon::pauseToggled, this, &AppController::togglePause);
    connect(m_tray, &WinTrayIcon::pauseForRequested, this, &AppController::pauseFor);
    connect(m_tray, &WinTrayIcon::pauseUntilTomorrowRequested, this, &AppController::pauseUntilTomorrow);
    connect(m_tray, &WinTrayIcon::pauseHotkeyPressed, this, [this] {
        const bool wasPaused = paused();
        togglePause();
        // Without a visible window there is no other sign that the shortcut worked.
        if (paused() != wasPaused && !m_mainWindowVisible)
            m_tray->showNotification(paused() ? tr("Breaks paused") : tr("Breaks resumed"));
    });
    connect(m_tray, &WinTrayIcon::profileRequested, this, [this](int index) {
        const QStringList ids = AppSettings::profileIds();
        if (index >= 0 && index < ids.size()) m_settings.setProfile(ids.at(index));
    });
    connect(m_tray, &WinTrayIcon::systemThemeChanged, this, &AppController::syncTheme);
    // Hours may have passed; do not wait for the next timer tick.
    connect(m_tray, &WinTrayIcon::sessionUnlocked, this, &AppController::onMinute);
    connect(m_tray, &WinTrayIcon::systemResumed, this, &AppController::onMinute);
    connect(m_tray, &WinTrayIcon::quitRequested, this, &AppController::quitApp);
    connect(m_tray, &WinTrayIcon::sessionLocked, &m_scheduler, &BreakScheduler::onSessionLocked);
    connect(m_tray, &WinTrayIcon::sessionUnlocked, &m_scheduler, &BreakScheduler::onSessionUnlocked);
    connect(m_tray, &WinTrayIcon::systemResumed, &m_scheduler, &BreakScheduler::onSystemResumed);
    retranslateTray();
}

void AppController::retranslateTray() {
    if (!m_tray) return;
    TrayMenu menu;
    menu.open = tr("Open EyeHealth");
    menu.breakNow = tr("Break now");
    menu.pause = paused() ? tr("Resume") : tr("Pause");
    menu.pauseFor = tr("Pause for");
    menu.pause30 = tr("30 minutes");
    menu.pause60 = tr("1 hour");
    menu.pauseTomorrow = tr("Until tomorrow");
    menu.profile = tr("Profile");
    for (const QString &id : AppSettings::profileIds())
        menu.profiles.append(profileName(id));
    menu.activeProfile = static_cast<int>(AppSettings::profileIds().indexOf(m_settings.profile()));
    menu.quit = tr("Quit");
    menu.canBreak = canBreakNow();
    menu.canPause = canPause();
    m_tray->setMenu(menu);
    updateTrayTooltip();
}

void AppController::updateTrayTooltip() {
    if (!m_tray) return;
    // Whole minutes, rounded up like the tooltip. States without a countdown show the logo.
    const bool counting = m_scheduler.state() == BreakScheduler::State::Working && m_settings.firstRunDone();
    m_tray->setBadge(counting && m_settings.trayMinutes()
                         ? QString::number(std::min(99, (remainingSeconds() + 59) / 60)) : QString());

    QString tip;
    switch (m_scheduler.state()) {
    case BreakScheduler::State::Paused:
        tip = pausedUntilText().isEmpty() ? tr("EyeHealth — paused")
                                          : tr("EyeHealth — paused until %1").arg(pausedUntilText());
        break;
    case BreakScheduler::State::OnBreak:
        tip = tr("EyeHealth — break (%1)").arg(formatTime(remainingSeconds()));
        break;
    case BreakScheduler::State::Suppressed:
        tip = waitingForCall() ? tr("EyeHealth — waiting for your call to end")
                               : tr("EyeHealth — waiting for fullscreen app");
        break;
    case BreakScheduler::State::OffHours:
        tip = tr("EyeHealth — outside working hours");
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
    const QString custom = m_settings.chimeFile();
    if (!custom.isEmpty() && QFileInfo(custom).isFile()) {
        const std::wstring path = QDir::toNativeSeparators(custom).toStdWString();
        if (PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT)) return;
    }
    // No own sound, or it was moved or cannot be played: use the built-in one.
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
