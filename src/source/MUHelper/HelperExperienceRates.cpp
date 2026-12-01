#include "MUHelper/HelperExperienceRates.h"

#include <algorithm>
#include <limits>

namespace MUHelper
{
void HelperExperienceRates::Reset()
{
    m_normal = m_master = 0;
    m_seconds = 0;
    m_running = false;
}

void HelperExperienceRates::Start(Clock::time_point now)
{
    if (m_running)
        return;
    Reset();
    m_started = now;
    m_running = true;
}

void HelperExperienceRates::Pause(Clock::time_point now)
{
    if (!m_running)
        return;
    m_seconds += std::max(0.0, std::chrono::duration<double>(now - m_started).count());
    m_running = false;
}

void HelperExperienceRates::Award(std::uint64_t experience, bool master)
{
    if (!m_running)
        return;
    auto& total = master ? m_master : m_normal;
    total += std::min(experience, std::numeric_limits<std::uint64_t>::max() - total);
}

std::uint64_t HelperExperienceRates::PerHour(bool master, Clock::time_point now) const
{
    constexpr long double SecondsPerHour = 3600;
    const auto active = m_running ? std::max(0.0, std::chrono::duration<double>(now - m_started).count()) : 0.0;
    const auto seconds = std::max(1.0, m_seconds + active);
    const long double rate = (master ? m_master : m_normal) * SecondsPerHour / seconds;
    const auto maximum = std::numeric_limits<std::uint64_t>::max();
    return rate >= static_cast<long double>(maximum) ? maximum : static_cast<std::uint64_t>(rate);
}
} // namespace MUHelper
