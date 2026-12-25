#include "WinMeetingDetector.h"
#include <windows.h>
#include <tlhelp32.h>
#include <string>

namespace {
constexpr wchar_t kStore[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\";

class RegKey {
public:
    RegKey(HKEY parent, const std::wstring &path) {
        if (RegOpenKeyExW(parent, path.c_str(), 0, KEY_READ, &m_key) != ERROR_SUCCESS)
            m_key = nullptr;
    }
    ~RegKey() { if (m_key) RegCloseKey(m_key); }
    RegKey(const RegKey &) = delete;
    RegKey &operator=(const RegKey &) = delete;
    explicit operator bool() const { return m_key != nullptr; }
    HKEY get() const { return m_key; }

private:
    HKEY m_key = nullptr;
};

ULONGLONG readQword(HKEY parent, const std::wstring &sub, const wchar_t *value, ULONGLONG fallback) {
    ULONGLONG data = 0;
    DWORD size = sizeof(data);
    const LSTATUS rc = RegGetValueW(parent, sub.c_str(), value, RRF_RT_REG_QWORD, nullptr, &data, &size);
    return rc == ERROR_SUCCESS ? data : fallback;
}

ULONGLONG bootTime() {
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    const ULONGLONG ticks = (static_cast<ULONGLONG>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
    return ticks - GetTickCount64() * 10'000;
}

bool isRunning(const std::wstring &exe) {
    const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return true; // cannot tell: trust the registry
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    for (BOOL ok = Process32FirstW(snapshot, &entry); ok && !found; ok = Process32NextW(snapshot, &entry))
        found = _wcsicmp(entry.szExeFile, exe.c_str()) == 0;
    CloseHandle(snapshot);
    return found;
}

// Classic programs are stored as their path with '#' instead of '\\', packaged ones as "Name_publisher".
QString findActive(const std::wstring &path, bool packaged) {
    const RegKey store(HKEY_CURRENT_USER, path);
    if (!store) return {};
    wchar_t name[512];
    for (DWORD i = 0;; ++i) {
        DWORD length = static_cast<DWORD>(std::size(name));
        const LSTATUS rc = RegEnumKeyExW(store.get(), i, name, &length, nullptr, nullptr, nullptr, nullptr);
        if (rc == ERROR_NO_MORE_ITEMS) return {};
        if (rc != ERROR_SUCCESS) continue;
        const std::wstring key(name, length);
        // In use: started, not stopped yet.
        const ULONGLONG started = readQword(store.get(), key, L"LastUsedTimeStart", 0);
        if (started == 0 || readQword(store.get(), key, L"LastUsedTimeStop", 1) != 0) continue;
        // A crash or power loss leaves the entry open forever, so make sure it is still true.
        if (started < bootTime()) continue;
        if (packaged)
            return QString::fromStdWString(key.substr(0, key.find(L'_')));
        const std::wstring exe = key.substr(key.find_last_of(L'#') + 1);
        if (isRunning(exe))
            return QString::fromStdWString(exe);
    }
}
}

QString WinMeetingDetector::activeApp() {
    for (const wchar_t *device : {L"microphone", L"webcam"}) {
        const std::wstring path = std::wstring(kStore) + device;
        QString app = findActive(path + L"\\NonPackaged", false);
        if (app.isEmpty()) app = findActive(path, true);
        if (!app.isEmpty()) return app;
    }
    return {};
}
