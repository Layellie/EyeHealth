#include <QGuiApplication>
#include <QAbstractNativeEventFilter>
#include <QQuickStyle>
#include <QIcon>
#include <QTimer>
#include <algorithm>
#include <windows.h>
#include "ui/AppController.h"

namespace {
class SingleInstanceFilter final : public QAbstractNativeEventFilter {
public:
    SingleInstanceFilter(UINT showMsg, AppController *controller)
        : m_showMsg(showMsg), m_controller(controller) {}

    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *) override {
        if (eventType == "windows_generic_MSG" || eventType == "windows_dispatcher_MSG") {
            const auto *msg = static_cast<MSG *>(message);
            if (msg && msg->message == m_showMsg) {
                m_controller->requestShowWindow();
                return true;
            }
        }
        return false;
    }

private:
    UINT m_showMsg;
    AppController *m_controller;
};

struct UniqueHandle {
    HANDLE handle = nullptr;
    ~UniqueHandle() { if (handle) CloseHandle(handle); }
};
}

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("EyeHealth"));
    app.setApplicationName(QStringLiteral("EyeHealth"));
    app.setApplicationVersion(QStringLiteral("1.1.0"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/eye.png")));
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    const QStringList args = app.arguments();
    const bool isTestRun = args.contains(QStringLiteral("--selftest"))
                           || args.contains(QStringLiteral("--test-break"))
                           || std::any_of(args.cbegin(), args.cend(), [](const QString &a) {
                                  return a.startsWith(QStringLiteral("--test-view="));
                              });

    const UINT showMsg = RegisterWindowMessageW(L"EyeHealth_ShowWindow_Msg");
    UniqueHandle instanceMutex;
    if (!isTestRun) {
        instanceMutex.handle = CreateMutexW(nullptr, TRUE, L"Local\\EyeHealth_SingleInstance_Mutex");
        if (instanceMutex.handle && GetLastError() == ERROR_ALREADY_EXISTS) {
            if (showMsg != 0 && !args.contains(QStringLiteral("--minimized")))
                PostMessageW(HWND_BROADCAST, showMsg, 0, 0);
            return 0;
        }
    }

    AppController controller(nullptr);
    AppController::setInstance(&controller);

    SingleInstanceFilter singleInstanceFilter(showMsg, &controller);
    if (!isTestRun && showMsg != 0)
        app.installNativeEventFilter(&singleInstanceFilter);

    if (!controller.startHidden() || isTestRun) {
        if (!controller.ensureUiLoaded(!controller.startHidden()))
            return 1;
    } else {
        QTimer::singleShot(200, &controller, &AppController::trimWorkingSet);
    }

    if (args.contains(QStringLiteral("--selftest")))
        QTimer::singleShot(1500, &controller, &AppController::quitApp);
    if (args.contains(QStringLiteral("--test-break")))
        QTimer::singleShot(2000, &controller, &AppController::breakNow);
    const int rc = app.exec();
    if (!isTestRun && showMsg != 0)
        app.removeNativeEventFilter(&singleInstanceFilter);
    return rc;
}
