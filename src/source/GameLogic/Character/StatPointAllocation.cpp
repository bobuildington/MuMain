#include "GameLogic/Character/StatPointAllocation.h"

#include <algorithm>

namespace GameLogic::Character
{
std::uint16_t StatPointAllocation::Available(std::uint16_t remaining) const
{
    return remaining > m_totalPending ? static_cast<std::uint16_t>(remaining - m_totalPending) : std::uint16_t{0};
}

bool StatPointAllocation::TryReserve(int stat, std::uint16_t remaining)
{
    if (stat < 0 || static_cast<std::size_t>(stat) >= StatCount || Available(remaining) == 0)
        return false;

    ++m_pending[stat];
    ++m_totalPending;
    return true;
}

std::uint16_t StatPointAllocation::Confirm(int stat, std::uint16_t amount, std::uint16_t remaining)
{
    if (stat < 0 || static_cast<std::size_t>(stat) >= StatCount || amount == 0)
        return remaining;

    const auto answered = std::min(m_pending[stat], amount);
    m_pending[stat] = static_cast<std::uint16_t>(m_pending[stat] - answered);
    m_totalPending -= answered;
    return remaining >= amount ? static_cast<std::uint16_t>(remaining - amount) : std::uint16_t{0};
}

void StatPointAllocation::Reject(int stat)
{
    if (stat < 0 || static_cast<std::size_t>(stat) >= StatCount || m_pending[stat] == 0)
        return;

    --m_pending[stat];
    --m_totalPending;
}

void StatPointAllocation::Clear()
{
    m_pending.fill(0);
    m_totalPending = 0;
}

StatPointAllocation& HeroStatPointAllocation()
{
    static StatPointAllocation allocation;
    return allocation;
}
} // namespace GameLogic::Character
