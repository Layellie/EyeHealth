#pragma once
#include <QObject>
#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include <type_traits>
#include "core/AppSettings.h"
#include "core/BreakScheduler.h"
#include "core/IntervalCounter.h"
#include "platform/FullscreenDetector.h"

class QQmlEngine;
class QJSEngine;
class WinTrayIcon;
class WinUpdateChecker;

struct AppSettingsForeign {
    Q_GADGET
    QML_FOREIGN(AppSettings)
    QML_NAMED_ELEMENT(AppSettings)
    QML_UNCREATABLE("Access via App.settings")
};

class AppController : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON
    Q_PROPERTY(AppSettings *settings READ settings CONSTANT)
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool onBreak READ onBreak NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool suppressed READ suppressed NOTIFY stateChanged)
    Q_PROPERTY(bool waitingForCall READ waitingForCall NOTIFY stateChanged)
    Q_PROPERTY(bool offHours READ offHours NOTIFY stateChanged)
    Q_PROPERTY(bool canPause READ canPause NOTIFY stateChanged)
    Q_PROPERTY(bool canBreakNow READ canBreakNow NOTIFY stateChanged)
    Q_PROPERTY(QString pausedUntilText READ pausedUntilText NOTIFY stateChanged)
    Q_PROPERTY(bool longBreak READ longBreak NOTIFY stateChanged)
    Q_PROPERTY(int breaksUntilLong READ breaksUntilLong NOTIFY longBreakProgressChanged)
    Q_PROPERTY(bool hotkeysFailed READ hotkeysFailed NOTIFY hotkeysFailedChanged)
    Q_PROPERTY(bool preBreakWarning READ preBreakWarning NOTIFY preBreakWarningChanged)
    Q_PROPERTY(QString activeTheme READ activeTheme NOTIFY activeThemeChanged)
    Q_PROPERTY(QString reminder READ reminder NOTIFY reminderChanged)
    Q_PROPERTY(QVariantList profiles READ profiles NOTIFY languageChanged)
    Q_PROPERTY(UpdateState updateState READ updateState NOTIFY updateStateChanged)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY updateStateChanged)
    Q_PROPERTY(bool quitting READ quitting NOTIFY quittingChanged)
    Q_PROPERTY(bool startHidden READ startHidden CONSTANT)
    Q_PROPERTY(bool showMainOnLoad READ showMainOnLoad CONSTANT)
    Q_PROPERTY(bool portable READ isPortable CONSTANT)
    Q_PROPERTY(QString currentLanguage READ currentLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString testView READ testView CONSTANT)
public:
    enum UpdateState { NotChecked, Checking, UpToDate, UpdateAvailable, CheckFailed };
    Q_ENUM(UpdateState)

    explicit AppController(QObject *parent); // no default argument, see the static_assert below
    ~AppController() override;

    static void setInstance(AppController *instance);
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    bool ensureUiLoaded(bool showMainWindow);
    void trimWorkingSet() const;

    AppSettings *settings() { return &m_settings; }
    int remainingSeconds() const { return m_scheduler.remainingSeconds(); }
    double progress() const;
    bool onBreak() const { return m_scheduler.state() == BreakScheduler::State::OnBreak; }
    bool paused() const { return m_scheduler.state() == BreakScheduler::State::Paused; }
    bool suppressed() const { return m_scheduler.state() == BreakScheduler::State::Suppressed; }
    bool waitingForCall() const { return m_scheduler.waitingForBusy(); }
    bool offHours() const { return m_scheduler.state() == BreakScheduler::State::OffHours; }
    // Strict mode must not be bypassed by pausing during a break.
    bool canPause() const { return !(onBreak() && m_settings.strictMode()); }
    bool canBreakNow() const { return !onBreak() && !paused(); }
    QString pausedUntilText() const;
    bool longBreak() const { return m_scheduler.longBreakActive(); }
    int breaksUntilLong() const { return m_scheduler.shortBreaksUntilLong(); }
    bool hotkeysFailed() const { return m_hotkeysFailed; }
    bool preBreakWarning() const { return m_scheduler.preBreakWarningActive(); }
    QString activeTheme() const { return m_activeTheme; }
    QString reminder() const { return m_reminder; } // "blink", "water" or empty
    QVariantList profiles() const;                  // [{text, value}]
    UpdateState updateState() const { return m_updateState; }
    QString latestVersion() const;
    bool quitting() const { return m_quitting; }
    bool startHidden() const { return m_startHidden; }
    bool showMainOnLoad() const { return m_showMainOnLoad; }
    bool isPortable() const { return AppSettings::isPortable(); }
    QString currentLanguage() const { return m_langInEffect; }
    QString appVersion() const;
    QString testView() const;

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void pauseFor(int minutes);
    Q_INVOKABLE void pauseUntilTomorrow();
    Q_INVOKABLE void breakNow();
    Q_INVOKABLE void skipBreak();
    Q_INVOKABLE void postponeBreak();
    Q_INVOKABLE void setLanguage(const QString &code);
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE QString formatTime(int seconds) const;
    Q_INVOKABLE void releaseWindowResources(QQuickWindow *window) const;
    Q_INVOKABLE void setMainWindowVisible(bool visible);
    Q_INVOKABLE bool fullscreenAppActive() const { return m_detector->isFullscreenAppActive(); }
    // Bottom right corner of the primary screen's work area.
    Q_INVOKABLE QPoint cornerPosition(const QSize &size, int margin) const;
    // `pos` when the window is fully visible there, otherwise the corner position.
    Q_INVOKABLE QPoint visiblePosition(const QPoint &pos, const QSize &size, int margin) const;
    Q_INVOKABLE void dismissReminder() { setReminder({}); }
    Q_INVOKABLE void playChime();
    Q_INVOKABLE void chooseChimeFile();
    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void openReleasePage() const;
    void requestShowWindow();

signals:
    void remainingChanged();
    void progressChanged();
    void stateChanged();
    void preBreakWarningChanged();
    void longBreakProgressChanged();
    void hotkeysFailedChanged();
    void activeThemeChanged();
    void reminderChanged();
    void updateStateChanged();
    void quittingChanged();
    void languageChanged();
    void showWindowRequested();

private:
    void applyLanguage(const QString &code, bool persist);
    void setupTray();
    void syncHotkeys();
    void pauseForSeconds(int seconds);
    void restoreTimedPause(const QDateTime &until);
    void refreshStatsAfterMidnight();
    void retranslateTray();
    void updateTrayTooltip();
    QString profileName(const QString &id) const;
    void onMinute();
    void syncTheme();
    void syncWorkHours();
    void advanceReminders(int seconds);
    void setReminder(const QString &kind);
    void setUpdateState(UpdateState state);
    void onUpdateChecked(const QString &tag);
    bool uiBusy() const;
    void syncAutostartOnStartup();
    void applyAutostart();
    void scheduleUiUnloadIfIdle();
    void unloadUiIfIdle();

    std::unique_ptr<QQmlApplicationEngine> m_engine;
    AppSettings m_settings;
    BreakScheduler m_scheduler;
    std::unique_ptr<FullscreenDetector> m_detector;
    QTranslator m_translator;
    WinTrayIcon *m_tray = nullptr;
    WinUpdateChecker *m_updateChecker = nullptr; // created on first use
    QTimer m_unloadTimer;
    QTimer m_minuteTimer;
    QTimer m_reminderTimer;
    IntervalCounter m_blink;
    IntervalCounter m_water;
    QByteArray m_chimeWav;
    QString m_lastTooltip;
    QString m_activeTheme;
    QString m_reminder;
    int m_reminderHoldSec = 0;
    UpdateState m_updateState = NotChecked;
    QDateTime m_nextUpdateCheck;
    bool m_choosingChime = false;
    bool m_startHidden = false;
    bool m_showMainOnLoad = true;
    bool m_mainWindowVisible = false;
    bool m_quitting = false;
    bool m_hotkeysFailed = false;
    QDate m_statsDay = QDate::currentDate();
    QString m_langInEffect;
};

// QML prefers a default constructor over create() for singletons. It would then run a second
// controller with its own scheduler and tray icon next to the one owned by main().
static_assert(!std::is_default_constructible_v<AppController>);
