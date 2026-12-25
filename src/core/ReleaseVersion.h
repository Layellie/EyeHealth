#pragma once
#include <QVersionNumber>

namespace ReleaseVersion {

// Accepts "1.2.0" and "v1.2.0". Null for anything else, including "v1.2.0-beta".
inline QVersionNumber parse(const QString &tag) {
    const QString text = tag.startsWith(QLatin1Char('v')) ? tag.mid(1) : tag;
    qsizetype suffix = 0;
    const QVersionNumber version = QVersionNumber::fromString(text, &suffix);
    return suffix == text.size() ? version : QVersionNumber();
}

inline bool isNewer(const QString &tag, const QString &current) {
    const QVersionNumber candidate = parse(tag);
    return !candidate.isNull() && candidate.normalized() > parse(current).normalized();
}

}
