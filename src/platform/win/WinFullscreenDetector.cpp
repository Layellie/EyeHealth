#include "WinFullscreenDetector.h"
#include <windows.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <algorithm>
#include <cwctype>

void WinFullscreenDetector::setExcludedProcesses(const QStringList &names) {
    m_excluded.clear();
    for (const QString &raw : names) {
        QString cleaned = raw.trimmed().toLower();
        if (cleaned.isEmpty()) continue;
        if (!cleaned.endsWith(QStringLiteral(".exe")))
            cleaned.append(QStringLiteral(".exe"));
        m_excluded.push_back(cleaned.toStdWString());
    }
}

bool WinFullscreenDetector::isExcludedProcess(unsigned long pid) const {
    if (m_excluded.empty() || pid == 0) return false;
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!proc) return false;
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD len = static_cast<DWORD>(std::size(buf));
    const BOOL ok = QueryFullProcessImageNameW(proc, 0, buf, &len);
    CloseHandle(proc);
    if (!ok || len == 0) return false;

    std::wstring path(buf, len);
    const size_t slash = path.find_last_of(L"\\/");
    std::wstring exe = (slash == std::wstring::npos) ? path : path.substr(slash + 1);
    std::transform(exe.begin(), exe.end(), exe.begin(), [](wchar_t c) { return std::towlower(c); });
    return std::find(m_excluded.begin(), m_excluded.end(), exe) != m_excluded.end();
}

bool WinFullscreenDetector::isFullscreenAppActive() const {
    HWND hwnd = GetForegroundWindow();
    DWORD pid = 0;
    if (hwnd) {
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId())
            return false; // never treat our own windows as fullscreen
        if (isExcludedProcess(pid))
            return true;
    }

    QUERY_USER_NOTIFICATION_STATE quns{};
    if (SUCCEEDED(SHQueryUserNotificationState(&quns))) {
        if (quns == QUNS_RUNNING_D3D_FULL_SCREEN ||
            quns == QUNS_PRESENTATION_MODE ||
            quns == QUNS_NOT_PRESENT)
            return true;
    }

    if (!hwnd || !IsWindowVisible(hwnd) || IsIconic(hwnd))
        return false;

    if (hwnd == GetDesktopWindow() || hwnd == GetShellWindow())
        return false;

    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    if (wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0)
        return false; // desktop shell

    // Avoid treating normal maximized desktop windows as fullscreen (e.g. with auto-hide taskbar).
    const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    if (IsZoomed(hwnd) && (style & WS_CAPTION) == WS_CAPTION)
        return false;

    RECT wr{};
    if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &wr, sizeof(wr)))) {
        if (!GetWindowRect(hwnd, &wr))
            return false;
    }

    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi))
        return false;

    return wr.left <= mi.rcMonitor.left && wr.top <= mi.rcMonitor.top &&
           wr.right >= mi.rcMonitor.right && wr.bottom >= mi.rcMonitor.bottom;
}
