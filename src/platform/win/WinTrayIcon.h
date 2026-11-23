#pragma once
#include <QObject>
#include <QString>

struct HWND__;
struct HICON__;

class WinTrayIcon : public QObject {
    Q_OBJECT
public:
    explicit WinTrayIcon(QObject *parent = nullptr);
    ~WinTrayIcon() override;

    bool isValid() const { return m_hwnd != nullptr; }
    HWND__ *windowHandle() const { return m_hwnd; }

    void setToolTip(const QString &tip);
    void setMenuLabels(const QString &showLabel, const QString &pauseLabel, const QString &quitLabel);
    static int systemIdleSeconds();

signals:
    void showRequested();
    void pauseToggled();
    void quitRequested();
    void sessionLocked();
    void sessionUnlocked();
    void systemResumed();

private:
    void addIcon();
    void showContextMenu();
    static long long __stdcall wndProc(HWND__ *hwnd, unsigned int msg, unsigned long long wp, long long lp);

    HWND__ *m_hwnd = nullptr;
    HICON__ *m_icon = nullptr;
    bool m_ownsIcon = false;
    bool m_wtsRegistered = false;
    unsigned int m_taskbarCreatedMsg = 0;
    QString m_tooltip;
    QString m_showLabel;
    QString m_pauseLabel;
    QString m_quitLabel;
};
