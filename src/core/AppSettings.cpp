#include "AppSettings.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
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
constexpr int kMinLongBreakEvery = 1;
constexpr int kMaxLongBreakEvery = 12;
constexpr int kMinLongBreakMinutes = 1;
constexpr int kMaxLongBreakMinutes = 60;
constexpr int kHistoryDays = 400;

struct Profile {
    const char *id;
    int workMinutes;
    int breakSeconds;
};
constexpr Profile kProfiles[] = {
    {"general", 20, 20},
    {"code", 25, 30},
    {"game", 45, 60},
    {"read", 15, 20},
};

const Profile &findProfile(const QString &id) {
    for (const Profile &p : kProfiles)
        if (id == QLatin1String(p.id)) return p;
    return kProfiles[0];
}

QString historyKey(const QDate &date) {
    return QStringLiteral("history/") + date.toString(Qt::ISODate);
}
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
    : QObject(parent), m_s(makeStore()) {
    migrateLegacyStats();
}

AppSettings::AppSettings(const QString &iniPath, QObject *parent)
    : QObject(parent),
      m_s(std::make_unique<QSettings>(iniPath, QSettings::IniFormat)) {
    migrateLegacyStats();
}

// v1.1.0 kept a single day in statsDate/completedBreaksToday.
void AppSettings::migrateLegacyStats() {
    if (!m_s->contains("statsDate")) return;
    const QDate date = QDate::fromString(m_s->value("statsDate").toString(), Qt::ISODate);
    const int count = m_s->value("completedBreaksToday", 0).toInt();
    if (date.isValid() && count > 0 && !m_s->contains(historyKey(date)))
        m_s->setValue(historyKey(date), count);
    m_s->remove("statsDate");
    m_s->remove("completedBreaksToday");
}

int AppSettings::workMinutes() const  { return std::clamp(m_s->value(durationKey("workMinutes"), findProfile(profile()).workMinutes).toInt(), kMinWorkMinutes, kMaxWorkMinutes); }
int AppSettings::breakSeconds() const { return std::clamp(m_s->value(durationKey("breakSeconds"), findProfile(profile()).breakSeconds).toInt(), kMinBreakSeconds, kMaxBreakSeconds); }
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
    return std::max(0, m_s->value(historyKey(date), 0).toInt());
}
void AppSettings::recordCompletedBreak(const QDate &today) {
    const int count = completedBreaksForDate(today) + 1;
    m_s->setValue(historyKey(today), count);
    if (count == 1) { // first break of the day: drop entries that are too old to be shown
        const QDate oldest = today.addDays(-kHistoryDays);
        m_s->beginGroup("history");
        const QStringList keys = m_s->childKeys();
        for (const QString &key : keys) {
            const QDate date = QDate::fromString(key, Qt::ISODate);
            if (!date.isValid() || date < oldest) m_s->remove(key);
        }
        m_s->endGroup();
    }
    emit completedBreaksTodayChanged();
}
QList<int> AppSettings::completedBreaksForWeek(const QDate &date) const {
    QList<int> days;
    days.reserve(7);
    for (int back = 6; back >= 0; --back)
        days.append(completedBreaksForDate(date.addDays(-back)));
    return days;
}
int AppSettings::streakForDate(const QDate &date) const {
    QDate day = completedBreaksForDate(date) > 0 ? date : date.addDays(-1);
    int streak = 0;
    while (streak < kHistoryDays && completedBreaksForDate(day) > 0) {
        ++streak;
        day = day.addDays(-1);
    }
    return streak;
}

QString AppSettings::theme() const { return m_s->value("theme", "graphite").toString(); }
bool AppSettings::miniMode() const { return m_s->value("miniMode", false).toBool(); }
bool AppSettings::hotkeysEnabled() const { return m_s->value("hotkeysEnabled", true).toBool(); }
bool AppSettings::longBreakEnabled() const { return m_s->value("longBreakEnabled", false).toBool(); }
int AppSettings::longBreakEvery() const { return std::clamp(m_s->value("longBreakEvery", 3).toInt(), kMinLongBreakEvery, kMaxLongBreakEvery); }
int AppSettings::longBreakMinutes() const { return std::clamp(m_s->value("longBreakMinutes", 5).toInt(), kMinLongBreakMinutes, kMaxLongBreakMinutes); }
QPoint AppSettings::miniPosition() const { return m_s->value("miniPosition", QPoint(-1, -1)).toPoint(); }
QDateTime AppSettings::pausedUntil() const { return QDateTime::fromString(m_s->value("pausedUntil").toString(), Qt::ISODate); }

void AppSettings::setTheme(const QString &v) { if (theme() == v) return; m_s->setValue("theme", v); emit themeChanged(); }
void AppSettings::setMiniMode(bool v) { if (miniMode() == v) return; m_s->setValue("miniMode", v); emit miniModeChanged(); }
void AppSettings::setHotkeysEnabled(bool v) { if (hotkeysEnabled() == v) return; m_s->setValue("hotkeysEnabled", v); emit hotkeysEnabledChanged(); }
void AppSettings::setLongBreakEnabled(bool v) { if (longBreakEnabled() == v) return; m_s->setValue("longBreakEnabled", v); emit longBreakEnabledChanged(); }
void AppSettings::setLongBreakEvery(int v) { v = std::clamp(v, kMinLongBreakEvery, kMaxLongBreakEvery); if (longBreakEvery() == v) return; m_s->setValue("longBreakEvery", v); emit longBreakEveryChanged(); }
void AppSettings::setLongBreakMinutes(int v) { v = std::clamp(v, kMinLongBreakMinutes, kMaxLongBreakMinutes); if (longBreakMinutes() == v) return; m_s->setValue("longBreakMinutes", v); emit longBreakMinutesChanged(); }
void AppSettings::setMiniPosition(const QPoint &v) { if (miniPosition() == v) return; m_s->setValue("miniPosition", v); emit miniPositionChanged(); }
int AppSettings::autoTheme() const { return std::clamp(m_s->value("autoTheme", 0).toInt(), 0, 2); }
int AppSettings::dayStart() const { return std::clamp(m_s->value("dayStart", 7 * 60).toInt(), 0, 1439); }
int AppSettings::nightStart() const { return std::clamp(m_s->value("nightStart", 19 * 60).toInt(), 0, 1439); }
int AppSettings::workDays() const { return std::clamp(m_s->value("workDays", 0b0011111).toInt(), 0, 127); }
int AppSettings::workDayStart() const { return std::clamp(m_s->value("workDayStart", 9 * 60).toInt(), 0, 1439); }
int AppSettings::workDayEnd() const { return std::clamp(m_s->value("workDayEnd", 18 * 60).toInt(), 0, 1439); }
int AppSettings::exerciseMode() const { return std::clamp(m_s->value("exerciseMode", 1).toInt(), 0, 2); }
int AppSettings::blinkMinutes() const { return std::clamp(m_s->value("blinkMinutes", 10).toInt(), 1, 120); }
int AppSettings::waterMinutes() const { return std::clamp(m_s->value("waterMinutes", 45).toInt(), 5, 240); }
QString AppSettings::dayTheme() const { return m_s->value("dayTheme", "paper").toString(); }
QString AppSettings::nightTheme() const { return m_s->value("nightTheme", "amber").toString(); }
bool AppSettings::pixelShift() const { return m_s->value("pixelShift", true).toBool(); }
bool AppSettings::workHoursEnabled() const { return m_s->value("workHoursEnabled", false).toBool(); }
bool AppSettings::meetingHold() const { return m_s->value("meetingHold", false).toBool(); }
bool AppSettings::blinkEnabled() const { return m_s->value("blinkEnabled", false).toBool(); }
bool AppSettings::waterEnabled() const { return m_s->value("waterEnabled", false).toBool(); }
bool AppSettings::trayMinutes() const { return m_s->value("trayMinutes", true).toBool(); }
bool AppSettings::updateCheck() const { return m_s->value("updateCheck", false).toBool(); }
QString AppSettings::chimeFile() const { return m_s->value("chimeFile", "").toString(); }
QString AppSettings::accentColor() const {
    static const QRegularExpression hex(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const QString v = m_s->value("accentColor").toString();
    return hex.match(v).hasMatch() ? v : QString();
}
QString AppSettings::profile() const { return QLatin1String(findProfile(m_s->value("profile").toString()).id); }
QStringList AppSettings::profileIds() {
    QStringList ids;
    for (const Profile &p : kProfiles) ids.append(QLatin1String(p.id));
    return ids;
}
QString AppSettings::durationKey(const char *name) const {
    const QString id = profile();
    return id == QLatin1String(kProfiles[0].id) ? QString::fromLatin1(name)
                                                : QStringLiteral("profiles/%1/%2").arg(id, QLatin1String(name));
}
QDateTime AppSettings::lastUpdateCheck() const { return QDateTime::fromString(m_s->value("lastUpdateCheck").toString(), Qt::ISODate); }
QString AppSettings::latestVersion() const { return m_s->value("latestVersion").toString(); }

void AppSettings::setAutoTheme(int v) { v = std::clamp(v, 0, 2); if (autoTheme() == v) return; m_s->setValue("autoTheme", v); emit autoThemeChanged(); }
void AppSettings::setDayStart(int v) { v = std::clamp(v, 0, 1439); if (dayStart() == v) return; m_s->setValue("dayStart", v); emit dayStartChanged(); }
void AppSettings::setNightStart(int v) { v = std::clamp(v, 0, 1439); if (nightStart() == v) return; m_s->setValue("nightStart", v); emit nightStartChanged(); }
void AppSettings::setWorkDays(int v) { v = std::clamp(v, 0, 127); if (workDays() == v) return; m_s->setValue("workDays", v); emit workDaysChanged(); }
void AppSettings::setWorkDayStart(int v) { v = std::clamp(v, 0, 1439); if (workDayStart() == v) return; m_s->setValue("workDayStart", v); emit workDayStartChanged(); }
void AppSettings::setWorkDayEnd(int v) { v = std::clamp(v, 0, 1439); if (workDayEnd() == v) return; m_s->setValue("workDayEnd", v); emit workDayEndChanged(); }
void AppSettings::setExerciseMode(int v) { v = std::clamp(v, 0, 2); if (exerciseMode() == v) return; m_s->setValue("exerciseMode", v); emit exerciseModeChanged(); }
void AppSettings::setBlinkMinutes(int v) { v = std::clamp(v, 1, 120); if (blinkMinutes() == v) return; m_s->setValue("blinkMinutes", v); emit blinkMinutesChanged(); }
void AppSettings::setWaterMinutes(int v) { v = std::clamp(v, 5, 240); if (waterMinutes() == v) return; m_s->setValue("waterMinutes", v); emit waterMinutesChanged(); }
void AppSettings::setDayTheme(const QString &v) { if (dayTheme() == v) return; m_s->setValue("dayTheme", v); emit dayThemeChanged(); }
void AppSettings::setNightTheme(const QString &v) { if (nightTheme() == v) return; m_s->setValue("nightTheme", v); emit nightThemeChanged(); }
void AppSettings::setPixelShift(bool v) { if (pixelShift() == v) return; m_s->setValue("pixelShift", v); emit pixelShiftChanged(); }
void AppSettings::setWorkHoursEnabled(bool v) { if (workHoursEnabled() == v) return; m_s->setValue("workHoursEnabled", v); emit workHoursEnabledChanged(); }
void AppSettings::setMeetingHold(bool v) { if (meetingHold() == v) return; m_s->setValue("meetingHold", v); emit meetingHoldChanged(); }
void AppSettings::setBlinkEnabled(bool v) { if (blinkEnabled() == v) return; m_s->setValue("blinkEnabled", v); emit blinkEnabledChanged(); }
void AppSettings::setWaterEnabled(bool v) { if (waterEnabled() == v) return; m_s->setValue("waterEnabled", v); emit waterEnabledChanged(); }
void AppSettings::setTrayMinutes(bool v) { if (trayMinutes() == v) return; m_s->setValue("trayMinutes", v); emit trayMinutesChanged(); }
void AppSettings::setUpdateCheck(bool v) { if (updateCheck() == v) return; m_s->setValue("updateCheck", v); emit updateCheckChanged(); }
void AppSettings::setChimeFile(const QString &v) { if (chimeFile() == v) return; m_s->setValue("chimeFile", v); emit chimeFileChanged(); }
// An empty or invalid value goes back to the accent of the theme.
void AppSettings::setAccentColor(const QString &v) {
    const QString before = accentColor();
    m_s->setValue("accentColor", v.trimmed());
    if (accentColor() != before) emit accentColorChanged();
}
void AppSettings::setProfile(const QString &v) {
    const QString id = QLatin1String(findProfile(v).id);
    if (profile() == id) return;
    m_s->setValue("profile", id);
    emit profileChanged();
    emit workMinutesChanged();
    emit breakSecondsChanged();
}
void AppSettings::setLastUpdateCheck(const QDateTime &v) { m_s->setValue("lastUpdateCheck", v.toString(Qt::ISODate)); }
void AppSettings::setLatestVersion(const QString &v) { m_s->setValue("latestVersion", v); }
void AppSettings::setPausedUntil(const QDateTime &v) {
    if (v.isValid()) m_s->setValue("pausedUntil", v.toString(Qt::ISODate));
    else m_s->remove("pausedUntil");
}

void AppSettings::setWorkMinutes(int v)  { v = std::clamp(v, kMinWorkMinutes, kMaxWorkMinutes); if (workMinutes() == v) return;  m_s->setValue(durationKey("workMinutes"), v);  emit workMinutesChanged(); }
void AppSettings::setBreakSeconds(int v) { v = std::clamp(v, kMinBreakSeconds, kMaxBreakSeconds); if (breakSeconds() == v) return; m_s->setValue(durationKey("breakSeconds"), v); emit breakSecondsChanged(); }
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
