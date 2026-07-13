#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QIcon>
#include <QTimer>
#include "ui/AppController.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("EyeHealth"));
    app.setApplicationName(QStringLiteral("EyeHealth"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/eye.svg")));
    app.setQuitOnLastWindowClosed(false);
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    AppController controller(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    engine.loadFromModule("EyeHealth", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (app.arguments().contains(QStringLiteral("--selftest")))
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);
    if (app.arguments().contains(QStringLiteral("--test-break")))
        QTimer::singleShot(2000, &controller, &AppController::breakNow);
    return app.exec();
}
