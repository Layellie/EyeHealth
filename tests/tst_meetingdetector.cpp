#include <QtTest>
#include <QCoreApplication>
#include <QFileInfo>
#include <windows.h>
#include "platform/win/WinMeetingDetector.h"

// Points HKEY_CURRENT_USER of this process at a scratch key, so the real privacy settings are never touched.
class TestMeetingDetector : public QObject {
    Q_OBJECT
    static constexpr wchar_t kScratch[] = L"Software\\EyeHealthUnitTest\\MeetingDetector";
    HKEY m_root = nullptr;

    static ULONGLONG now() {
        FILETIME ft{};
        GetSystemTimeAsFileTime(&ft);
        return (static_cast<ULONGLONG>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
    }
    static void setUse(const QString &app, ULONGLONG start, ULONGLONG stop) {
        const std::wstring path =
            (QStringLiteral("Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\") + app)
                .toStdWString();
        QCOMPARE(RegSetKeyValueW(HKEY_CURRENT_USER, path.c_str(), L"LastUsedTimeStart", REG_QWORD, &start, sizeof(start)),
                 ERROR_SUCCESS);
        QCOMPARE(RegSetKeyValueW(HKEY_CURRENT_USER, path.c_str(), L"LastUsedTimeStop", REG_QWORD, &stop, sizeof(stop)),
                 ERROR_SUCCESS);
    }
    static QString ownExe() { return QFileInfo(QCoreApplication::applicationFilePath()).fileName(); }

private slots:
    void init() {
        QCOMPARE(RegCreateKeyExW(HKEY_CURRENT_USER, kScratch, 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS,
                                 nullptr, &m_root, nullptr), ERROR_SUCCESS);
        QCOMPARE(RegOverridePredefKey(HKEY_CURRENT_USER, m_root), ERROR_SUCCESS);
    }
    void cleanup() {
        RegOverridePredefKey(HKEY_CURRENT_USER, nullptr);
        RegCloseKey(m_root);
        RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\EyeHealthUnitTest");
    }

    void nothingRecorded() { QCOMPARE(WinMeetingDetector::activeApp(), QString()); }
    void finishedUseIsIgnored() {
        setUse("microphone\\NonPackaged\\C:#Apps#" + ownExe(), now() - 100, now());
        setUse("webcam\\Some.App_abc123", now() - 100, now());
        QCOMPARE(WinMeetingDetector::activeApp(), QString());
    }
    void runningProgramIsFound() {
        setUse("microphone\\NonPackaged\\C:#Apps#finished.exe", now() - 100, now());
        setUse("microphone\\NonPackaged\\C:#Apps#" + ownExe(), now() - 100, 0);
        QCOMPARE(WinMeetingDetector::activeApp(), ownExe());
    }
    void cameraOfPackagedAppIsFound() {
        setUse("webcam\\Some.App_abc123", now() - 100, 0);
        QCOMPARE(WinMeetingDetector::activeApp(), QStringLiteral("Some.App"));
    }
    void entriesLeftByACrashAreIgnored() {
        // The program is gone
        setUse("microphone\\NonPackaged\\C:#Apps#no_such_program_4711.exe", now() - 100, 0);
        // Started before the last boot
        setUse("webcam\\Some.App_abc123", 1, 0);
        QCOMPARE(WinMeetingDetector::activeApp(), QString());
    }
};
QTEST_GUILESS_MAIN(TestMeetingDetector)
#include "tst_meetingdetector.moc"
