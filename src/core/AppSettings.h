#pragma once
#include <QObject>
#include <QDate>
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
    Q_PROPERTY(int completedBreaksToday READ completedBreaksToday NOTIFY completedBreaksTodayChanged)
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
    bool hasStartWithWindowsSetting() const;
    bool startMinimized() const;    void setStartMinimized(bool v);
    bool idleResetEnabled() const;  void setIdleResetEnabled(bool v);
    int idleThresholdMinutes() const; void setIdleThresholdMinutes(int v);
    QString excludedApps() const;   void setExcludedApps(const QString &v);
    bool preBreakNoticeEnabled() const; void setPreBreakNoticeEnabled(bool v);
    bool strictMode() const;        void setStrictMode(bool v);
    int completedBreaksToday() const;
    int completedBreaksForDate(const QDate &date) const;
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
    void completedBreaksTodayChanged();

private:
    std::unique_ptr<QSettings> m_s;
};
