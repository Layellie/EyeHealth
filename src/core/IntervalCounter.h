#pragma once
#include <algorithm>

// Counts working seconds and becomes due once per interval. Stays due until reset() is called,
// so a reminder that cannot be shown right now is only delayed.
class IntervalCounter {
public:
    // 0 turns the counter off.
    void setInterval(int seconds) {
        m_interval = std::max(0, seconds);
        m_elapsed = 0;
    }
    void advance(int seconds) {
        if (m_interval > 0) m_elapsed = std::min(m_interval, m_elapsed + std::max(0, seconds));
    }
    bool due() const { return m_interval > 0 && m_elapsed >= m_interval; }
    void reset() { m_elapsed = 0; }

private:
    int m_interval = 0;
    int m_elapsed = 0;
};
