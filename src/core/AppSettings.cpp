#include "AppSettings.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <algorithm>

namespace {
constexpr int kMinWorkMinutes = 1;
constexpr int kMaxWorkMinutes = 240;
constexpr int kMinBreakSeconds = 1;
constexpr int kMaxBreakSeconds = 1800;
constexpr int kMinFullscreenBehavior = 0;
constexpr int kMaxFullscreenBehavior = 2;
constexpr int kMinIdleMinutes = 1;
constexpr int kMaxIdleMinutes = 60;
}

static std::unique_ptr<QSettings> makeStore() {
    if (AppSettings::isPortable()) {
        const QString ini = QDir(QCoreApplication::applicationDirPath())
                                .filePath(QStringLiteral("EyeHealth.ini"));
        return std::make_unique<QSettings>(ini, QSettings::IniFormat);
    }
    return std::make_unique<QSettings>();
}

bool AppSettings::isPortable() {
    return QFileInfo::exists(QDir(QCoreApplication::applicationDirPath())
                                 .filePath(QStringLiteral("portable")));
}

AppSettings::AppSettings(QObject *parent)
    : QObject(parent), m_s(makeStore()) {}

AppSettings::AppSettings(const QString &iniPath, QObject *parent)
    : QObject(parent),
      m_s(std::make_unique<QSettings>(iniPath, QSettings::IniFormat)) {}

int AppSettings::workMinutes() const  { return std::clamp(m_s->value("workMinutes", 20).toInt(), kMinWorkMinutes, kMaxWorkMinutes); }
int AppSettings::breakSeconds() const { return std::clamp(m_s->value("breakSeconds", 20).toInt(), kMinBreakSeconds, kMaxBreakSeconds); }
QString AppSettings::language() const { return m_s->value("language").toString(); }
int AppSettings::fullscreenBehavior() const { return std::clamp(m_s->value("fullscreenBehavior", 0).toInt(), kMinFullscreenBehavior, kMaxFullscreenBehavior); }
bool AppSettings::chimeEnabled() const { return m_s->value("chimeEnabled", true).toBool(); }
bool AppSettings::firstRunDone() const { return m_s->value("firstRunDone", false).toBool(); }
bool AppSettings::startWithWindows() const { return m_s->value("startWithWindows", false).toBool(); }
bool AppSettings::hasStartWithWindowsSetting() const { return m_s->contains("startWithWindows"); }
bool AppSettings::startMinimized() const { return m_s->value("startMinimized", false).toBool(); }
bool AppSettings::idleResetEnabled() const { return m_s->value("idleResetEnabled", true).toBool(); }
int AppSettings::idleThresholdMinutes() const { return std::clamp(m_s->value("idleThresholdMinutes", 3).toInt(), kMinIdleMinutes, kMaxIdleMinutes); }
QString AppSettings::excludedApps() const { return m_s->value("excludedApps").toString(); }
bool AppSettings::preBreakNoticeEnabled() const { return m_s->value("preBreakNoticeEnabled", true).toBool(); }
bool AppSettings::strictMode() const { return m_s->value("strictMode", false).toBool(); }
int AppSettings::completedBreaksToday() const {
    return completedBreaksForDate(QDate::currentDate());
}
int AppSettings::completedBreaksForDate(const QDate &date) const {
    if (m_s->value("statsDate").toString() != date.toString(Qt::ISODate))
        return 0;
    return std::max(0, m_s->value("completedBreaksToday", 0).toInt());
}
void AppSettings::recordCompletedBreak(const QDate &today) {
    const QString keyDate = today.toString(Qt::ISODate);
    const int count = completedBreaksForDate(today) + 1;
    m_s->setValue("statsDate", keyDate);
    m_s->setValue("completedBreaksToday", count);
    emit completedBreaksTodayChanged();
}

void AppSettings::setWorkMinutes(int v)  { v = std::clamp(v, kMinWorkMinutes, kMaxWorkMinutes); if (workMinutes() == v) return;  m_s->setValue("workMinutes", v);  emit workMinutesChanged(); }
void AppSettings::setBreakSeconds(int v) { v = std::clamp(v, kMinBreakSeconds, kMaxBreakSeconds); if (breakSeconds() == v) return; m_s->setValue("breakSeconds", v); emit breakSecondsChanged(); }
void AppSettings::setLanguage(const QString &v) { if (language() == v) return; m_s->setValue("language", v); emit languageChanged(); }
void AppSettings::setFullscreenBehavior(int v) { v = std::clamp(v, kMinFullscreenBehavior, kMaxFullscreenBehavior); if (fullscreenBehavior() == v) return; m_s->setValue("fullscreenBehavior", v); emit fullscreenBehaviorChanged(); }
void AppSettings::setChimeEnabled(bool v) { if (chimeEnabled() == v) return; m_s->setValue("chimeEnabled", v); emit chimeEnabledChanged(); }
void AppSettings::setFirstRunDone(bool v) { if (firstRunDone() == v) return; m_s->setValue("firstRunDone", v); emit firstRunDoneChanged(); }
void AppSettings::setStartWithWindows(bool v) { if (startWithWindows() == v) return; m_s->setValue("startWithWindows", v); emit startWithWindowsChanged(); }
void AppSettings::setStartMinimized(bool v) { if (startMinimized() == v) return; m_s->setValue("startMinimized", v); emit startMinimizedChanged(); }
void AppSettings::setIdleResetEnabled(bool v) { if (idleResetEnabled() == v) return; m_s->setValue("idleResetEnabled", v); emit idleResetEnabledChanged(); }
void AppSettings::setIdleThresholdMinutes(int v) { v = std::clamp(v, kMinIdleMinutes, kMaxIdleMinutes); if (idleThresholdMinutes() == v) return; m_s->setValue("idleThresholdMinutes", v); emit idleThresholdMinutesChanged(); }
void AppSettings::setExcludedApps(const QString &v) { const QString trimmed = v.trimmed(); if (excludedApps() == trimmed) return; m_s->setValue("excludedApps", trimmed); emit excludedAppsChanged(); }
void AppSettings::setPreBreakNoticeEnabled(bool v) { if (preBreakNoticeEnabled() == v) return; m_s->setValue("preBreakNoticeEnabled", v); emit preBreakNoticeEnabledChanged(); }
void AppSettings::setStrictMode(bool v) { if (strictMode() == v) return; m_s->setValue("strictMode", v); emit strictModeChanged(); }
