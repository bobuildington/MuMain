#include "MUHelper/HelperSessionStats.h"

#include <algorithm>
#include <limits>

namespace MUHelper
{
void HelperSessionStats::Start(Clock::time_point now)
{
    if (!m_running)
    {
        m_started = now;
        m_running = true;
    }
}

double HelperSessionStats::Seconds(Clock::time_point now) const
{
    return m_seconds + (m_running ? std::max(0.0, std::chrono::duration<double>(now - m_started).count()) : 0);
}

void HelperSessionStats::Pause(Clock::time_point now)
{
    m_seconds = Seconds(now);
    m_running = false;
}

void HelperSessionStats::Reset(Clock::time_point now)
{
    const bool running = m_running;
    *this = {};
    if (running)
        Start(now);
}

void HelperSessionStats::Award(std::uint64_t experience, bool master, bool kill)
{
    if (!m_running)
        return;
    auto& total = master ? m_masterExperience : m_experience;
    total += std::min(experience, std::numeric_limits<std::uint64_t>::max() - total);
    if (kill)
        ++m_kills;
}

void HelperSessionStats::Pickup(int category)
{
    if (category >= 0 && category < static_cast<int>(m_pickups.size()))
        ++m_pickups[category];
}

void HelperSessionStats::PotionRequest()
{
    if (m_running)
        ++m_potionRequests;
}
void HelperSessionStats::Death()
{
    if (m_running)
        ++m_deaths;
}
void HelperSessionStats::Recovery()
{
    if (m_running)
        ++m_recoveries;
}
} // namespace MUHelper
