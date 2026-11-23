#pragma once
#include <QStringList>

class FullscreenDetector {
public:
    virtual ~FullscreenDetector() = default;
    virtual bool isFullscreenAppActive() const = 0;
    virtual void setExcludedProcesses(const QStringList &names) { Q_UNUSED(names); }
};
