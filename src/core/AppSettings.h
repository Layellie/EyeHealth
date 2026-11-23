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
    bool hasStartWithWindowsSetting() const;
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
