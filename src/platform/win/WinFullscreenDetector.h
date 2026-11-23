#pragma once
#include "platform/FullscreenDetector.h"
#include <string>
#include <vector>

class WinFullscreenDetector : public FullscreenDetector {
public:
    bool isFullscreenAppActive() const override;
    void setExcludedProcesses(const QStringList &names) override;

private:
    bool isExcludedProcess(unsigned long pid) const;
    std::vector<std::wstring> m_excluded;
};
