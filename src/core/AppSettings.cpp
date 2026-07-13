#include "AppSettings.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>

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

int AppSettings::workMinutes() const  { return m_s->value("workMinutes", 20).toInt(); }
int AppSettings::breakSeconds() const { return m_s->value("breakSeconds", 20).toInt(); }
QString AppSettings::language() const { return m_s->value("language").toString(); }
int AppSettings::fullscreenBehavior() const { return m_s->value("fullscreenBehavior", 0).toInt(); }
bool AppSettings::chimeEnabled() const { return m_s->value("chimeEnabled", true).toBool(); }
bool AppSettings::firstRunDone() const { return m_s->value("firstRunDone", false).toBool(); }
bool AppSettings::startWithWindows() const { return m_s->value("startWithWindows", false).toBool(); }
bool AppSettings::startMinimized() const { return m_s->value("startMinimized", false).toBool(); }

void AppSettings::setWorkMinutes(int v)  { if (workMinutes() == v) return;  m_s->setValue("workMinutes", v);  emit workMinutesChanged(); }
void AppSettings::setBreakSeconds(int v) { if (breakSeconds() == v) return; m_s->setValue("breakSeconds", v); emit breakSecondsChanged(); }
void AppSettings::setLanguage(const QString &v) { if (language() == v) return; m_s->setValue("language", v); emit languageChanged(); }
void AppSettings::setFullscreenBehavior(int v) { if (fullscreenBehavior() == v) return; m_s->setValue("fullscreenBehavior", v); emit fullscreenBehaviorChanged(); }
void AppSettings::setChimeEnabled(bool v) { if (chimeEnabled() == v) return; m_s->setValue("chimeEnabled", v); emit chimeEnabledChanged(); }
void AppSettings::setFirstRunDone(bool v) { if (firstRunDone() == v) return; m_s->setValue("firstRunDone", v); emit firstRunDoneChanged(); }
void AppSettings::setStartWithWindows(bool v) { if (startWithWindows() == v) return; m_s->setValue("startWithWindows", v); emit startWithWindowsChanged(); }
void AppSettings::setStartMinimized(bool v) { if (startMinimized() == v) return; m_s->setValue("startMinimized", v); emit startMinimizedChanged(); }
