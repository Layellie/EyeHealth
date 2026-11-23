#include "WinTrayIcon.h"
#include <windows.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include <cwchar>

namespace {
constexpr wchar_t kTrayWndClass[] = L"EyeHealthTrayMessageWindow";
constexpr UINT kTrayCallbackMsg = WM_APP + 1;
constexpr UINT kTrayIconId = 1;
constexpr UINT kCmdShow = 1001;
constexpr UINT kCmdPause = 1002;
constexpr UINT kCmdQuit = 1003;
}

WinTrayIcon::WinTrayIcon(QObject *parent) : QObject(parent) {
    HINSTANCE hInst = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = reinterpret_cast<WNDPROC>(&WinTrayIcon::wndProc);
    wc.hInstance = hInst;
    wc.lpszClassName = kTrayWndClass;
    RegisterClassExW(&wc);

    m_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");

    m_hwnd = CreateWindowExW(0, kTrayWndClass, L"EyeHealthTray", 0,
                             0, 0, 0, 0, nullptr, nullptr, hInst, this);
    if (!m_hwnd)
        return;

    const int cx = GetSystemMetrics(SM_CXSMICON);
    const int cy = GetSystemMetrics(SM_CYSMICON);
    m_icon = static_cast<HICON>(
        LoadImageW(hInst, L"IDI_ICON1", IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR));
    if (m_icon) {
        m_ownsIcon = true;
    } else {
        m_icon = LoadIconW(nullptr, IDI_APPLICATION);
    }

    m_wtsRegistered = (WTSRegisterSessionNotification(m_hwnd, NOTIFY_FOR_THIS_SESSION) != FALSE);
    addIcon();
}

WinTrayIcon::~WinTrayIcon() {
    if (m_hwnd) {
        if (m_wtsRegistered) {
            WTSUnRegisterSessionNotification(m_hwnd);
            m_wtsRegistered = false;
        }
        NOTIFYICONDATAW nid{};
        nid.cbSize = sizeof(nid);
        nid.hWnd = m_hwnd;
        nid.uID = kTrayIconId;
        Shell_NotifyIconW(NIM_DELETE, &nid);
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    if (m_icon && m_ownsIcon) {
        DestroyIcon(m_icon);
        m_icon = nullptr;
    }
}

void WinTrayIcon::addIcon() {
    if (!m_hwnd) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = m_hwnd;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = kTrayCallbackMsg;
    nid.hIcon = m_icon;
    const std::wstring tip = m_tooltip.toStdWString();
    wcsncpy_s(nid.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_ADD, &nid);
}

void WinTrayIcon::setToolTip(const QString &tip) {
    m_tooltip = tip;
    if (!m_hwnd) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = m_hwnd;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_TIP;
    const std::wstring wtip = m_tooltip.toStdWString();
    wcsncpy_s(nid.szTip, wtip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void WinTrayIcon::setMenuLabels(const QString &showLabel, const QString &pauseLabel, const QString &quitLabel) {
    m_showLabel = showLabel;
    m_pauseLabel = pauseLabel;
    m_quitLabel = quitLabel;
}

int WinTrayIcon::systemIdleSeconds() {
    LASTINPUTINFO lii{};
    lii.cbSize = sizeof(lii);
    if (!GetLastInputInfo(&lii))
        return 0;
    const DWORD elapsedMs = GetTickCount() - lii.dwTime;
    return static_cast<int>(elapsedMs / 1000);
}

void WinTrayIcon::showContextMenu() {
    if (!m_hwnd) return;
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    const std::wstring showW = m_showLabel.toStdWString();
    const std::wstring pauseW = m_pauseLabel.toStdWString();
    const std::wstring quitW = m_quitLabel.toStdWString();

    AppendMenuW(menu, MF_STRING, kCmdShow, showW.c_str());
    AppendMenuW(menu, MF_STRING, kCmdPause, pauseW.c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdQuit, quitW.c_str());

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(m_hwnd);
    const UINT cmd = TrackPopupMenuEx(
        menu, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY,
        pt.x, pt.y, m_hwnd, nullptr);
    PostMessageW(m_hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);

    switch (cmd) {
    case kCmdShow:  emit showRequested(); break;
    case kCmdPause: emit pauseToggled();  break;
    case kCmdQuit:  emit quitRequested(); break;
    default: break;
    }
}

long long __stdcall WinTrayIcon::wndProc(HWND__ *hwnd, unsigned int msg,
                                         unsigned long long wp, long long lp) {
    if (msg == WM_NCCREATE) {
        const auto *cs = reinterpret_cast<const CREATESTRUCTW *>(lp);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    auto *self = reinterpret_cast<WinTrayIcon *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self) {
        if (msg == kTrayCallbackMsg) {
            if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) {
                emit self->showRequested();
                return 0;
            }
            if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
                self->showContextMenu();
                return 0;
            }
        } else if (self->m_taskbarCreatedMsg != 0 && msg == self->m_taskbarCreatedMsg) {
            self->addIcon();
            return 0;
        } else if (msg == WM_WTSSESSION_CHANGE) {
            if (wp == WTS_SESSION_LOCK)
                emit self->sessionLocked();
            else if (wp == WTS_SESSION_UNLOCK)
                emit self->sessionUnlocked();
            return 0;
        } else if (msg == WM_POWERBROADCAST) {
            if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND)
                emit self->systemResumed();
            return TRUE;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
