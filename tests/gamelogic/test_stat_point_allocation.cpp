#include "doctest.h"
#include "GameLogic/Character/StatPointAllocation.h"

#include <cstdint>
#include <limits>

using GameLogic::Character::StatPointAllocation;

TEST_CASE("A triple click cannot reserve the last stat point more than once [stat_points]")
{
    for (int stat = 0; stat < static_cast<int>(StatPointAllocation::StatCount); ++stat)
    {
        CAPTURE(stat);
        StatPointAllocation allocation;
        std::uint16_t remaining = 1;
        REQUIRE(allocation.TryReserve(stat, remaining));
        CHECK_FALSE(allocation.TryReserve(stat, remaining));
        CHECK_FALSE(allocation.TryReserve(stat, remaining));
        CHECK(allocation.Available(remaining) == 0);
        remaining = allocation.Confirm(stat, 1, remaining);
        CHECK(remaining == 0);
        CHECK_FALSE(allocation.TryReserve(stat, remaining));
    }
}

TEST_CASE("Rapid mixed-stat clicks share one earned point budget [stat_points]")
{
    StatPointAllocation allocation;
    std::uint16_t remaining = 2;
    REQUIRE(allocation.TryReserve(0, remaining));
    REQUIRE(allocation.TryReserve(1, remaining));
    CHECK_FALSE(allocation.TryReserve(2, remaining));
    remaining = allocation.Confirm(1, 1, remaining);
    CHECK(remaining == 1);
    CHECK(allocation.Available(remaining) == 0);
    CHECK_FALSE(allocation.TryReserve(3, remaining));
    remaining = allocation.Confirm(0, 1, remaining);
    CHECK(remaining == 0);
    CHECK(allocation.Available(remaining) == 0);
}

TEST_CASE("Unsolicited and oversized success replies never wrap stat points [stat_points]")
{
    for (std::uint16_t remaining : std::array<std::uint16_t, 3>{0, 1, 2})
    {
        for (std::uint16_t amount : std::array<std::uint16_t, 3>{1, 2, 65535})
        {
            CAPTURE(remaining);
            CAPTURE(amount);
            StatPointAllocation allocation;
            const auto expected = remaining >= amount ? remaining - amount : 0;
            CHECK(allocation.Confirm(0, amount, remaining) == expected);
        }
    }
}

TEST_CASE("Batch stat replies release only the reservations they answer [stat_points]")
{
    StatPointAllocation allocation;
    std::uint16_t remaining = 5;
    REQUIRE(allocation.TryReserve(0, remaining));
    REQUIRE(allocation.TryReserve(0, remaining));
    REQUIRE(allocation.TryReserve(1, remaining));
    remaining = allocation.Confirm(0, 2, remaining);
    CHECK(remaining == 3);
    CHECK(allocation.Available(remaining) == 2);
    remaining = allocation.Confirm(1, 1, remaining);
    CHECK(remaining == 2);
    CHECK(allocation.Available(remaining) == 2);
}

TEST_CASE("A rejected request releases one matching reservation without adding points [stat_points]")
{
    StatPointAllocation allocation;
    REQUIRE(allocation.TryReserve(0, 2));
    REQUIRE(allocation.TryReserve(1, 2));
    allocation.Reject(0);
    CHECK(allocation.Available(2) == 1);
    allocation.Reject(0);
    CHECK(allocation.Available(2) == 1);
    REQUIRE(allocation.TryReserve(2, 2));
    CHECK_FALSE(allocation.TryReserve(3, 2));
}

TEST_CASE("Unknown stat IDs and zero success amounts cannot alter the budget [stat_points]")
{
    StatPointAllocation allocation;
    REQUIRE(allocation.TryReserve(0, 1));
    for (int stat : {-1, 5, 255})
    {
        CHECK_FALSE(allocation.TryReserve(stat, 1));
        allocation.Reject(stat);
        CHECK(allocation.Confirm(stat, 1, 1) == 1);
        CHECK(allocation.Available(1) == 0);
    }
    CHECK(allocation.Confirm(0, 0, 1) == 1);
    CHECK(allocation.Available(1) == 0);
}

TEST_CASE("Level-up points do not discard outstanding stat reservations [stat_points]")
{
    StatPointAllocation allocation;
    REQUIRE(allocation.TryReserve(0, 1));
    std::uint16_t remaining = 6;
    CHECK(allocation.Available(remaining) == 5);
    for (int click = 0; click < 5; ++click)
        REQUIRE(allocation.TryReserve(1, remaining));
    CHECK_FALSE(allocation.TryReserve(2, remaining));
    remaining = allocation.Confirm(0, 1, remaining);
    CHECK(allocation.Available(remaining) == 0);
}

TEST_CASE("Lost replies stay reserved until a fresh character session [stat_points]")
{
    StatPointAllocation allocation;
    REQUIRE(allocation.TryReserve(0, 1));
    for (int attempt = 0; attempt < 100; ++attempt)
        CHECK_FALSE(allocation.TryReserve(0, 1));
    allocation.Clear();
    CHECK(allocation.Available(1) == 1);
    REQUIRE(allocation.TryReserve(4, 1));
    CHECK(allocation.Confirm(4, 1, 1) == 0);
}

TEST_CASE("The maximum wire point count cannot overflow reservation counters [stat_points]")
{
    StatPointAllocation allocation;
    constexpr auto maximum = std::numeric_limits<std::uint16_t>::max();
    for (std::uint32_t click = 0; click < maximum; ++click)
    {
        if (!allocation.TryReserve(0, maximum))
            FAIL("A valid reservation was refused before the wire limit");
    }
    CHECK_FALSE(allocation.TryReserve(0, maximum));
    CHECK(allocation.Available(maximum) == 0);
    CHECK(allocation.Confirm(0, maximum, maximum) == 0);
    CHECK(allocation.Available(maximum) == maximum);
}

TEST_CASE("An answer cannot free pending points for another stat [stat_points]")
{
    StatPointAllocation allocation;
    REQUIRE(allocation.TryReserve(0, 1));
    CHECK(allocation.Confirm(1, 1, 1) == 0);
    CHECK(allocation.Available(1) == 0);
    allocation.Clear();
    CHECK(allocation.Available(0) == 0);
}
