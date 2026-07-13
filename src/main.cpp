#include <QApplication>
#include <QQmlApplicationEngine>
#include <QTimer>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("EyeHealth"));
    app.setApplicationName(QStringLiteral("EyeHealth"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));

    QQmlApplicationEngine engine;
    engine.loadFromModule("EyeHealth", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (app.arguments().contains(QStringLiteral("--selftest")))
        QTimer::singleShot(1500, &app, &QCoreApplication::quit);
    return app.exec();
}
