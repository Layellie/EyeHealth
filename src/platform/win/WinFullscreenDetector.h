#pragma once
#include "platform/FullscreenDetector.h"

class WinFullscreenDetector : public FullscreenDetector {
public:
    bool isFullscreenAppActive() const override;
};
