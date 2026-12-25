#pragma once
#include <QObject>
#include <QString>
#include <QStringList>

struct HWND__;
struct HICON__;

struct TrayMenu {
    QString open, breakNow, pause, pauseFor, pause30, pause60, pauseTomorrow, profile, quit;
    QStringList profiles;
    int activeProfile = 0;
    bool canBreak = true;
    bool canPause = true;
};

class WinTrayIcon : public QObject {
    Q_OBJECT
public:
    explicit WinTrayIcon(QObject *parent = nullptr);
    ~WinTrayIcon() override;

    bool isValid() const { return m_hwnd != nullptr; }
    HWND__ *windowHandle() const { return m_hwnd; }

    void setToolTip(const QString &tip);
    void setMenu(const TrayMenu &menu) { m_menu = menu; }
    // Ctrl+Alt+Shift+B / P. Returns false when another program already owns one of them.
    bool setHotkeysEnabled(bool enabled);
    void showNotification(const QString &text);
    // Replaces the logo with up to two characters, e.g. the remaining minutes. Empty restores the logo.
    void setBadge(const QString &text);
    static bool appsUseDarkTheme();
    static int systemIdleSeconds();

signals:
    void showRequested();
    void breakRequested();
    void pauseToggled();
    void pauseForRequested(int minutes);
    void pauseUntilTomorrowRequested();
    void profileRequested(int index);
    void pauseHotkeyPressed();
    void systemThemeChanged();
    void quitRequested();
    void sessionLocked();
    void sessionUnlocked();
    void systemResumed();

private:
    void addIcon();
    void showContextMenu();
    void applyBadge();
    HICON__ *shownIcon() const { return m_badgeIcon ? m_badgeIcon : m_icon; }
    static long long __stdcall wndProc(HWND__ *hwnd, unsigned int msg, unsigned long long wp, long long lp);

    HWND__ *m_hwnd = nullptr;
    HICON__ *m_icon = nullptr;
    HICON__ *m_badgeIcon = nullptr;
    QString m_badge;
    bool m_ownsIcon = false;
    bool m_wtsRegistered = false;
    unsigned int m_taskbarCreatedMsg = 0;
    QString m_tooltip;
    TrayMenu m_menu;
};
