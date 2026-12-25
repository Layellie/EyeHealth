#include "WinTrayIcon.h"
#include <windows.h>
#include <shellapi.h>
#include <wtsapi32.h>
#include <algorithm>
#include <cstdint>
#include <cwchar>
#include <iterator>

namespace {
constexpr wchar_t kTrayWndClass[] = L"EyeHealthTrayMessageWindow";
constexpr UINT kTrayCallbackMsg = WM_APP + 1;
constexpr UINT kTrayIconId = 1;
constexpr UINT kCmdShow = 1001;
constexpr UINT kCmdPause = 1002;
constexpr UINT kCmdQuit = 1003;
constexpr UINT kCmdBreak = 1004;
constexpr UINT kCmdPause30 = 1005;
constexpr UINT kCmdPause60 = 1006;
constexpr UINT kCmdPauseTomorrow = 1007;
constexpr UINT kCmdProfileFirst = 1100;
constexpr int kHotkeyBreak = 1;
constexpr int kHotkeyPause = 2;

void appendItem(HMENU menu, UINT flags, UINT_PTR id, const QString &label) {
    AppendMenuW(menu, MF_STRING | flags, id, reinterpret_cast<LPCWSTR>(label.utf16()));
}

bool usesLightTheme(const wchar_t *value) {
    DWORD light = 0;
    DWORD size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 value, RRF_RT_REG_DWORD, nullptr, &light, &size);
    return light != 0;
}

// Draws text on a transparent icon. GDI has no alpha channel, so white-on-black coverage becomes the alpha.
HICON createTextIcon(const std::wstring &text, int width, int height, bool white) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height; // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return nullptr;
    void *bits = nullptr;
    HBITMAP color = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    HBITMAP mask = CreateBitmap(width, height, 1, 1, nullptr);
    HICON icon = nullptr;
    if (color && mask && bits) {
        const HGDIOBJ oldBitmap = SelectObject(dc, color);
        // As large as possible; narrow it when two wide digits would not fit.
        HFONT font = nullptr;
        for (int size = height + 2; size > 6; --size) {
            font = CreateFontW(-size, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                               CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            if (!font) break;
            const HGDIOBJ previous = SelectObject(dc, font);
            SIZE extent{};
            GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
            if (extent.cx <= width) break; // stays selected
            SelectObject(dc, previous);
            DeleteObject(font);
            font = nullptr;
        }
        if (font) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, RGB(255, 255, 255));
            RECT rect{0, 0, width, height};
            DrawTextW(dc, text.c_str(), -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP | DT_NOPREFIX);
            GdiFlush();
            auto *pixels = static_cast<std::uint32_t *>(bits);
            for (int i = 0; i < width * height; ++i) {
                const std::uint32_t alpha = pixels[i] & 0xFF;
                pixels[i] = (alpha << 24) | (white ? alpha * 0x010101u : 0u);
            }
            ICONINFO iconInfo{};
            iconInfo.fIcon = TRUE;
            iconInfo.hbmColor = color;
            iconInfo.hbmMask = mask;
            icon = CreateIconIndirect(&iconInfo);
        }
        SelectObject(dc, GetStockObject(SYSTEM_FONT));
        if (font) DeleteObject(font);
        SelectObject(dc, oldBitmap);
    }
    if (mask) DeleteObject(mask);
    if (color) DeleteObject(color);
    DeleteDC(dc);
    return icon;
}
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
        setHotkeysEnabled(false);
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
    if (m_badgeIcon) DestroyIcon(m_badgeIcon);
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
    nid.hIcon = shownIcon();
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

bool WinTrayIcon::setHotkeysEnabled(bool enabled) {
    if (!m_hwnd) return false;
    UnregisterHotKey(m_hwnd, kHotkeyBreak);
    UnregisterHotKey(m_hwnd, kHotkeyPause);
    if (!enabled) return true;
    // Ctrl+Alt alone equals AltGr on Turkish keyboards, so Shift is part of the combination.
    constexpr UINT mods = MOD_CONTROL | MOD_ALT | MOD_SHIFT | MOD_NOREPEAT;
    const bool breakOk = RegisterHotKey(m_hwnd, kHotkeyBreak, mods, 'B') != FALSE;
    const bool pauseOk = RegisterHotKey(m_hwnd, kHotkeyPause, mods, 'P') != FALSE;
    return breakOk && pauseOk;
}

void WinTrayIcon::showNotification(const QString &text) {
    if (!m_hwnd) return;
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = m_hwnd;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_INFO | NIF_REALTIME; // realtime: drop it instead of queueing when it cannot be shown
    nid.dwInfoFlags = NIIF_NOSOUND | NIIF_RESPECT_QUIET_TIME;
    const std::wstring info = text.toStdWString();
    wcsncpy_s(nid.szInfo, info.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void WinTrayIcon::setBadge(const QString &text) {
    if (m_badge == text) return;
    m_badge = text;
    applyBadge();
}

void WinTrayIcon::applyBadge() {
    if (!m_hwnd) return;
    HICON previous = m_badgeIcon;
    m_badgeIcon = m_badge.isEmpty() ? nullptr
                                    : createTextIcon(m_badge.toStdWString(), GetSystemMetrics(SM_CXSMICON),
                                                     GetSystemMetrics(SM_CYSMICON), !usesLightTheme(L"SystemUsesLightTheme"));
    NOTIFYICONDATAW nid{};
    nid.cbSize = sizeof(nid);
    nid.hWnd = m_hwnd;
    nid.uID = kTrayIconId;
    nid.uFlags = NIF_ICON;
    nid.hIcon = shownIcon();
    Shell_NotifyIconW(NIM_MODIFY, &nid);
    if (previous) DestroyIcon(previous);
}

bool WinTrayIcon::appsUseDarkTheme() { return !usesLightTheme(L"AppsUseLightTheme"); }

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

    const UINT pauseFlags = m_menu.canPause ? MF_ENABLED : MF_GRAYED;
    appendItem(menu, 0, kCmdShow, m_menu.open);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    appendItem(menu, m_menu.canBreak ? MF_ENABLED : MF_GRAYED, kCmdBreak, m_menu.breakNow);
    appendItem(menu, pauseFlags, kCmdPause, m_menu.pause);
    if (HMENU span = CreatePopupMenu()) { // owned and destroyed by the parent menu
        appendItem(span, 0, kCmdPause30, m_menu.pause30);
        appendItem(span, 0, kCmdPause60, m_menu.pause60);
        appendItem(span, 0, kCmdPauseTomorrow, m_menu.pauseTomorrow);
        appendItem(menu, MF_POPUP | pauseFlags, reinterpret_cast<UINT_PTR>(span), m_menu.pauseFor);
    }
    const UINT profileCount = static_cast<UINT>(m_menu.profiles.size());
    if (HMENU profiles = CreatePopupMenu()) {
        for (UINT i = 0; i < profileCount; ++i)
            appendItem(profiles, 0, kCmdProfileFirst + i, m_menu.profiles.at(i));
        if (profileCount > 0)
            CheckMenuRadioItem(profiles, kCmdProfileFirst, kCmdProfileFirst + profileCount - 1,
                               kCmdProfileFirst + static_cast<UINT>(m_menu.activeProfile), MF_BYCOMMAND);
        appendItem(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(profiles), m_menu.profile);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    appendItem(menu, 0, kCmdQuit, m_menu.quit);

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
    case kCmdBreak: emit breakRequested(); break;
    case kCmdPause: emit pauseToggled();  break;
    case kCmdPause30: emit pauseForRequested(30); break;
    case kCmdPause60: emit pauseForRequested(60); break;
    case kCmdPauseTomorrow: emit pauseUntilTomorrowRequested(); break;
    case kCmdQuit:  emit quitRequested(); break;
    default:
        if (cmd >= kCmdProfileFirst && cmd < kCmdProfileFirst + profileCount)
            emit profileRequested(static_cast<int>(cmd - kCmdProfileFirst));
        break;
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
        } else if (msg == WM_HOTKEY) {
            if (wp == kHotkeyBreak) emit self->breakRequested();
            else if (wp == kHotkeyPause) emit self->pauseHotkeyPressed();
            return 0;
        } else if (msg == WM_WTSSESSION_CHANGE) {
            if (wp == WTS_SESSION_LOCK)
                emit self->sessionLocked();
            else if (wp == WTS_SESSION_UNLOCK)
                emit self->sessionUnlocked();
            return 0;
        } else if (msg == WM_SETTINGCHANGE) {
            if (lp && wcscmp(reinterpret_cast<const wchar_t *>(lp), L"ImmersiveColorSet") == 0) {
                self->applyBadge(); // the taskbar may have switched between light and dark
                emit self->systemThemeChanged();
            }
        } else if (msg == WM_POWERBROADCAST) {
            if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND)
                emit self->systemResumed();
            return TRUE;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
