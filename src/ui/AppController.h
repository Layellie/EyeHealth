#pragma once
#include <QObject>
#include <QByteArray>
#include <QQuickWindow>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include "core/AppSettings.h"
#include "core/BreakScheduler.h"
#include "platform/FullscreenDetector.h"

class QQmlEngine;
class QJSEngine;
class QQmlApplicationEngine;
class WinTrayIcon;

struct AppSettingsForeign {
    Q_GADGET
    QML_FOREIGN(AppSettings)
    QML_NAMED_ELEMENT(AppSettings)
    QML_UNCREATABLE("Access via App.settings")
};

class AppController : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON
    Q_PROPERTY(AppSettings *settings READ settings CONSTANT)
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool onBreak READ onBreak NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool suppressed READ suppressed NOTIFY stateChanged)
    Q_PROPERTY(bool preBreakWarning READ preBreakWarning NOTIFY preBreakWarningChanged)
    Q_PROPERTY(bool quitting READ quitting NOTIFY quittingChanged)
    Q_PROPERTY(bool startHidden READ startHidden CONSTANT)
    Q_PROPERTY(bool portable READ isPortable CONSTANT)
    Q_PROPERTY(QString currentLanguage READ currentLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString testView READ testView CONSTANT)
public:
    explicit AppController(QQmlApplicationEngine *engine, QObject *parent = nullptr);
    ~AppController() override;

    static void setInstance(AppController *instance);
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    AppSettings *settings() { return &m_settings; }
    int remainingSeconds() const { return m_scheduler.remainingSeconds(); }
    double progress() const;
    bool onBreak() const { return m_scheduler.state() == BreakScheduler::State::OnBreak; }
    bool paused() const { return m_scheduler.state() == BreakScheduler::State::Paused; }
    bool suppressed() const { return m_scheduler.state() == BreakScheduler::State::Suppressed; }
    bool preBreakWarning() const { return m_scheduler.preBreakWarningActive(); }
    bool quitting() const { return m_quitting; }
    bool startHidden() const { return m_startHidden; }
    bool isPortable() const { return AppSettings::isPortable(); }
    QString currentLanguage() const { return m_langInEffect; }
    QString appVersion() const;
    QString testView() const;

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void breakNow();
    Q_INVOKABLE void skipBreak();
    Q_INVOKABLE void postponeBreak();
    Q_INVOKABLE void setLanguage(const QString &code);
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE QString formatTime(int seconds) const;
    Q_INVOKABLE void releaseWindowResources(QQuickWindow *window) const;
    void requestShowWindow() { emit showWindowRequested(); }

signals:
    void remainingChanged();
    void progressChanged();
    void stateChanged();
    void preBreakWarningChanged();
    void quittingChanged();
    void languageChanged();
    void showWindowRequested();

private:
    void applyLanguage(const QString &code, bool persist);
    void setupTray();
    void retranslateTray();
    void updateTrayTooltip();
    void playChime();
    void syncAutostartOnStartup();
    void applyAutostart();

    QQmlApplicationEngine *m_engine;
    AppSettings m_settings;
    BreakScheduler m_scheduler;
    std::unique_ptr<FullscreenDetector> m_detector;
    QTranslator m_translator;
    WinTrayIcon *m_tray = nullptr;
    QByteArray m_chimeWav;
    QString m_lastTooltip;
    bool m_startHidden = false;
    bool m_quitting = false;
    QString m_langInEffect;
};
