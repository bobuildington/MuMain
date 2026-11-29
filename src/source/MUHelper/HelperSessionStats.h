#pragma once

#include <array>
#include <chrono>
#include <cstdint>

namespace MUHelper
{
class HelperSessionStats
{
public:
    using Clock = std::chrono::steady_clock;
    void Start(Clock::time_point now);
    void Pause(Clock::time_point now);
    void Reset(Clock::time_point now);
    double Seconds(Clock::time_point now) const;
    void Award(std::uint64_t experience, bool master, bool kill);
    void Pickup(int category);
    void PotionRequest();
    void Death();
    void Recovery();
    bool Running() const
    {
        return m_running;
    }
    std::uint64_t Experience() const
    {
        return m_experience;
    }
    std::uint64_t MasterExperience() const
    {
        return m_masterExperience;
    }
    std::uint64_t Kills() const
    {
        return m_kills;
    }
    std::uint64_t Deaths() const
    {
        return m_deaths;
    }
    std::uint64_t PotionRequests() const
    {
        return m_potionRequests;
    }
    std::uint64_t Recoveries() const
    {
        return m_recoveries;
    }
    const std::array<std::uint64_t, 3>& Pickups() const
    {
        return m_pickups;
    }

private:
    Clock::time_point m_started{};
    double m_seconds = 0;
    bool m_running = false;
    std::uint64_t m_experience = 0, m_masterExperience = 0, m_kills = 0;
    std::uint64_t m_deaths = 0, m_potionRequests = 0, m_recoveries = 0;
    std::array<std::uint64_t, 3> m_pickups{}; // Zen piles, equipment, other items.
};
} // namespace MUHelper
