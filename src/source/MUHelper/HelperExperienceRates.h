#pragma once

#include <chrono>
#include <cstdint>

namespace MUHelper
{
// Observes server XP awards during one helper run; it never controls combat.
class HelperExperienceRates
{
public:
    using Clock = std::chrono::steady_clock;
    void Start(Clock::time_point now);
    void Pause(Clock::time_point now);
    void Reset();
    void Award(std::uint64_t experience, bool master);
    std::uint64_t PerHour(bool master, Clock::time_point now) const;

private:
    Clock::time_point m_started{};
    double m_seconds = 0;
    std::uint64_t m_normal = 0, m_master = 0;
    bool m_running = false;
};
} // namespace MUHelper
