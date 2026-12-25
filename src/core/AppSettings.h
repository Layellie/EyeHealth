#pragma once
#include <QObject>
#include <QDate>
#include <QDateTime>
#include <QList>
#include <QPoint>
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
    Q_PROPERTY(bool idleResetEnabled READ idleResetEnabled WRITE setIdleResetEnabled NOTIFY idleResetEnabledChanged)
    Q_PROPERTY(int idleThresholdMinutes READ idleThresholdMinutes WRITE setIdleThresholdMinutes NOTIFY idleThresholdMinutesChanged)
    Q_PROPERTY(QString excludedApps READ excludedApps WRITE setExcludedApps NOTIFY excludedAppsChanged)
    Q_PROPERTY(bool preBreakNoticeEnabled READ preBreakNoticeEnabled WRITE setPreBreakNoticeEnabled NOTIFY preBreakNoticeEnabledChanged)
    Q_PROPERTY(bool strictMode READ strictMode WRITE setStrictMode NOTIFY strictModeChanged)
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(bool miniMode READ miniMode WRITE setMiniMode NOTIFY miniModeChanged)
    Q_PROPERTY(bool hotkeysEnabled READ hotkeysEnabled WRITE setHotkeysEnabled NOTIFY hotkeysEnabledChanged)
    Q_PROPERTY(bool longBreakEnabled READ longBreakEnabled WRITE setLongBreakEnabled NOTIFY longBreakEnabledChanged)
    Q_PROPERTY(int longBreakEvery READ longBreakEvery WRITE setLongBreakEvery NOTIFY longBreakEveryChanged)
    Q_PROPERTY(int longBreakMinutes READ longBreakMinutes WRITE setLongBreakMinutes NOTIFY longBreakMinutesChanged)
    Q_PROPERTY(QPoint miniPosition READ miniPosition WRITE setMiniPosition NOTIFY miniPositionChanged)
    Q_PROPERTY(int autoTheme READ autoTheme WRITE setAutoTheme NOTIFY autoThemeChanged)
    Q_PROPERTY(QString dayTheme READ dayTheme WRITE setDayTheme NOTIFY dayThemeChanged)
    Q_PROPERTY(QString nightTheme READ nightTheme WRITE setNightTheme NOTIFY nightThemeChanged)
    Q_PROPERTY(int dayStart READ dayStart WRITE setDayStart NOTIFY dayStartChanged)
    Q_PROPERTY(int nightStart READ nightStart WRITE setNightStart NOTIFY nightStartChanged)
    Q_PROPERTY(QString accentColor READ accentColor WRITE setAccentColor NOTIFY accentColorChanged)
    Q_PROPERTY(bool pixelShift READ pixelShift WRITE setPixelShift NOTIFY pixelShiftChanged)
    Q_PROPERTY(bool workHoursEnabled READ workHoursEnabled WRITE setWorkHoursEnabled NOTIFY workHoursEnabledChanged)
    Q_PROPERTY(int workDays READ workDays WRITE setWorkDays NOTIFY workDaysChanged)
    Q_PROPERTY(int workDayStart READ workDayStart WRITE setWorkDayStart NOTIFY workDayStartChanged)
    Q_PROPERTY(int workDayEnd READ workDayEnd WRITE setWorkDayEnd NOTIFY workDayEndChanged)
    Q_PROPERTY(bool meetingHold READ meetingHold WRITE setMeetingHold NOTIFY meetingHoldChanged)
    Q_PROPERTY(int exerciseMode READ exerciseMode WRITE setExerciseMode NOTIFY exerciseModeChanged)
    Q_PROPERTY(bool blinkEnabled READ blinkEnabled WRITE setBlinkEnabled NOTIFY blinkEnabledChanged)
    Q_PROPERTY(int blinkMinutes READ blinkMinutes WRITE setBlinkMinutes NOTIFY blinkMinutesChanged)
    Q_PROPERTY(bool waterEnabled READ waterEnabled WRITE setWaterEnabled NOTIFY waterEnabledChanged)
    Q_PROPERTY(int waterMinutes READ waterMinutes WRITE setWaterMinutes NOTIFY waterMinutesChanged)
    Q_PROPERTY(QString profile READ profile WRITE setProfile NOTIFY profileChanged)
    Q_PROPERTY(bool trayMinutes READ trayMinutes WRITE setTrayMinutes NOTIFY trayMinutesChanged)
    Q_PROPERTY(bool updateCheck READ updateCheck WRITE setUpdateCheck NOTIFY updateCheckChanged)
    Q_PROPERTY(QString chimeFile READ chimeFile WRITE setChimeFile NOTIFY chimeFileChanged)
    Q_PROPERTY(int completedBreaksToday READ completedBreaksToday NOTIFY completedBreaksTodayChanged)
    Q_PROPERTY(QList<int> lastSevenDays READ lastSevenDays NOTIFY completedBreaksTodayChanged)
    Q_PROPERTY(int streakDays READ streakDays NOTIFY completedBreaksTodayChanged)
public:
    enum AutoTheme { FixedTheme = 0, FollowWindows = 1, FollowClock = 2 };
    enum ExerciseMode { NoExercises = 0, LongBreaksOnly = 1, EveryBreak = 2 };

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
    bool hasStartWithWindowsSetting() const;
    bool startMinimized() const;    void setStartMinimized(bool v);
    bool idleResetEnabled() const;  void setIdleResetEnabled(bool v);
    int idleThresholdMinutes() const; void setIdleThresholdMinutes(int v);
    QString excludedApps() const;   void setExcludedApps(const QString &v);
    bool preBreakNoticeEnabled() const; void setPreBreakNoticeEnabled(bool v);
    bool strictMode() const;        void setStrictMode(bool v);
    QString theme() const; void setTheme(const QString &v);
    bool miniMode() const; void setMiniMode(bool v);
    bool hotkeysEnabled() const; void setHotkeysEnabled(bool v);
    bool longBreakEnabled() const; void setLongBreakEnabled(bool v);
    int longBreakEvery() const; void setLongBreakEvery(int v);
    int longBreakMinutes() const; void setLongBreakMinutes(int v);
    QPoint miniPosition() const; void setMiniPosition(const QPoint &v);
    int autoTheme() const; void setAutoTheme(int v);
    QString dayTheme() const; void setDayTheme(const QString &v);
    QString nightTheme() const; void setNightTheme(const QString &v);
    int dayStart() const; void setDayStart(int v);
    int nightStart() const; void setNightStart(int v);
    QString accentColor() const; void setAccentColor(const QString &v);
    bool pixelShift() const; void setPixelShift(bool v);
    bool workHoursEnabled() const; void setWorkHoursEnabled(bool v);
    int workDays() const; void setWorkDays(int v);
    int workDayStart() const; void setWorkDayStart(int v);
    int workDayEnd() const; void setWorkDayEnd(int v);
    bool meetingHold() const; void setMeetingHold(bool v);
    int exerciseMode() const; void setExerciseMode(int v);
    bool blinkEnabled() const; void setBlinkEnabled(bool v);
    int blinkMinutes() const; void setBlinkMinutes(int v);
    bool waterEnabled() const; void setWaterEnabled(bool v);
    int waterMinutes() const; void setWaterMinutes(int v);
    QString profile() const; void setProfile(const QString &v);
    bool trayMinutes() const; void setTrayMinutes(bool v);
    bool updateCheck() const; void setUpdateCheck(bool v);
    QString chimeFile() const; void setChimeFile(const QString &v);
    // Work and break durations are stored per profile. "general" uses the plain keys of older versions.
    static QStringList profileIds();
    QDateTime lastUpdateCheck() const; void setLastUpdateCheck(const QDateTime &v);
    QString latestVersion() const;  void setLatestVersion(const QString &v);
    // End of a timed pause, so a restart does not cancel it. Invalid when there is none.
    QDateTime pausedUntil() const;  void setPausedUntil(const QDateTime &v);
    int completedBreaksToday() const;
    int completedBreaksForDate(const QDate &date) const;
    // Oldest day first, `date` last.
    QList<int> completedBreaksForWeek(const QDate &date) const;
    QList<int> lastSevenDays() const { return completedBreaksForWeek(QDate::currentDate()); }
    // Consecutive days with at least one break. A day without a break yet does not end the streak.
    int streakForDate(const QDate &date) const;
    int streakDays() const { return streakForDate(QDate::currentDate()); }
    // Re-evaluates day based values, e.g. after midnight.
    void refreshStats() { emit completedBreaksTodayChanged(); }
    void recordCompletedBreak(const QDate &today = QDate::currentDate());

signals:
    void workMinutesChanged();
    void breakSecondsChanged();
    void languageChanged();
    void fullscreenBehaviorChanged();
    void chimeEnabledChanged();
    void firstRunDoneChanged();
    void startWithWindowsChanged();
    void startMinimizedChanged();
    void idleResetEnabledChanged();
    void idleThresholdMinutesChanged();
    void excludedAppsChanged();
    void preBreakNoticeEnabledChanged();
    void strictModeChanged();
    void themeChanged();
    void miniModeChanged();
    void hotkeysEnabledChanged();
    void longBreakEnabledChanged();
    void longBreakEveryChanged();
    void longBreakMinutesChanged();
    void miniPositionChanged();
    void autoThemeChanged();
    void dayThemeChanged();
    void nightThemeChanged();
    void dayStartChanged();
    void nightStartChanged();
    void accentColorChanged();
    void pixelShiftChanged();
    void workHoursEnabledChanged();
    void workDaysChanged();
    void workDayStartChanged();
    void workDayEndChanged();
    void meetingHoldChanged();
    void exerciseModeChanged();
    void blinkEnabledChanged();
    void blinkMinutesChanged();
    void waterEnabledChanged();
    void waterMinutesChanged();
    void profileChanged();
    void trayMinutesChanged();
    void updateCheckChanged();
    void chimeFileChanged();
    void completedBreaksTodayChanged();

private:
    void migrateLegacyStats();
    QString durationKey(const char *name) const;
    std::unique_ptr<QSettings> m_s;
};
