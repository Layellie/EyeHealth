#pragma once
#include <QObject>
#include <QTranslator>
#include <memory>
#include "core/AppSettings.h"
#include "core/BreakScheduler.h"
#include "platform/FullscreenDetector.h"

class QQmlApplicationEngine;
class QSystemTrayIcon;
class QAction;
class QMenu;

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(AppSettings *settings READ settings CONSTANT)
    Q_PROPERTY(int remainingSeconds READ remainingSeconds NOTIFY remainingChanged)
    Q_PROPERTY(double progress READ progress NOTIFY remainingChanged)
    Q_PROPERTY(bool onBreak READ onBreak NOTIFY stateChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY stateChanged)
    Q_PROPERTY(bool suppressed READ suppressed NOTIFY stateChanged)
    Q_PROPERTY(bool startHidden READ startHidden CONSTANT)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString testView READ testView CONSTANT)
public:
    explicit AppController(QQmlApplicationEngine *engine, QObject *parent = nullptr);

    AppSettings *settings() { return &m_settings; }
    int remainingSeconds() const { return m_scheduler.remainingSeconds(); }
    double progress() const;
    bool onBreak() const { return m_scheduler.state() == BreakScheduler::State::OnBreak; }
    bool paused() const { return m_scheduler.state() == BreakScheduler::State::Paused; }
    bool suppressed() const { return m_scheduler.state() == BreakScheduler::State::Suppressed; }
    bool startHidden() const { return m_startHidden; }
    QString appVersion() const;
    QString testView() const;

    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void breakNow();
    Q_INVOKABLE void skipBreak();
    Q_INVOKABLE void postponeBreak();
    Q_INVOKABLE void setLanguage(const QString &code);
    Q_INVOKABLE void quitApp();
    Q_INVOKABLE QString formatTime(int seconds) const;

signals:
    void remainingChanged();
    void stateChanged();
    void showWindowRequested();

private:
    void applyLanguage(const QString &code, bool persist);
    void setupTray();
    void retranslateTray();
    void playChime();
    void applyAutostart();

    QQmlApplicationEngine *m_engine;
    AppSettings m_settings;
    BreakScheduler m_scheduler;
    std::unique_ptr<FullscreenDetector> m_detector;
    QTranslator m_translator;
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_trayMenu = nullptr;
    QAction *m_actShow = nullptr;
    QAction *m_actPause = nullptr;
    QAction *m_actQuit = nullptr;
    bool m_startHidden = false;
    QString m_langInEffect;
};
