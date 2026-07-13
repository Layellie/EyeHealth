#pragma once

class FullscreenDetector {
public:
    virtual ~FullscreenDetector() = default;
    virtual bool isFullscreenAppActive() const = 0;
};
