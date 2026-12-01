#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace GameLogic::Character
{
// Reserve clicks until the server answers, so a burst cannot spend the same last point repeatedly.
// This is session state, independent of the window or theme. Unanswered requests remain reserved;
// neither time passing nor reopening the window makes an uncertain point safe to spend again.
class StatPointAllocation
{
public:
    static constexpr std::size_t StatCount = 5;

    [[nodiscard]] std::uint16_t Available(std::uint16_t remaining) const;
    [[nodiscard]] bool TryReserve(int stat, std::uint16_t remaining);
    // Successful server answers charge the confirmed pool once and release matching reservations.
    // Unsolicited or oversized answers may reduce it to zero, never wrap it to 65,535.
    [[nodiscard]] std::uint16_t Confirm(int stat, std::uint16_t amount, std::uint16_t remaining);
    void Reject(int stat);
    void Clear();

private:
    std::array<std::uint16_t, StatCount> m_pending{};
    std::uint32_t m_totalPending = 0;
};

StatPointAllocation& HeroStatPointAllocation();
} // namespace GameLogic::Character
