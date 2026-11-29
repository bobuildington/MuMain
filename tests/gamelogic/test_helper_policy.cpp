#include "doctest.h"

#include "MUHelper/HelperLootRule.h"
#include "MUHelper/HelperProfileDocument.h"
#include "MUHelper/HelperSessionStats.h"
#include "MUHelper/HelperSettings.h"
#include "json.hpp"

#include <limits>

TEST_CASE("Structured helper rules require level AND Luck, independent of display names [helper][policy]")
{
    MUHelper::HelperLootRule rule;
    rule.type = 8 * 512 + 18; // Grand Soul Armor, verified against Group08_Armor.json.
    rule.minimumLevel = 3;
    rule.luck = 1;
    for (int level = 0; level <= 15; ++level)
        for (const bool luck : {false, true})
        {
            MUHelper::HelperLootItem item{rule.type, 8, 3, level, luck, false, false};
            CHECK(MUHelper::Matches(rule, item) == (level >= 3 && luck));
        }
    rule.exactLevel = 3;
    CHECK_FALSE(MUHelper::Matches(rule, {rule.type, 8, 3, 4, true, false, false}));
    CHECK_FALSE(MUHelper::Matches(rule, {rule.type + 1, 8, 3, 3, true, false, false}));
}

TEST_CASE("Helper exclusions beat desirable inclusions and legacy pick all [helper][policy]")
{
    MUHelper::HelperLootItem item{5 * 512 + 9, 5, 0, 3, true, true, false};
    MUHelper::HelperLootRule include;
    include.group = 5;
    include.priority = 7;
    MUHelper::HelperLootRule exclude;
    exclude.type = item.type;
    exclude.exclude = true;
    CHECK(MUHelper::PickupPriority(item, {include}, true, false) == 7);
    CHECK(MUHelper::PickupPriority(item, {include, exclude}, false, true) == -1);
    CHECK(MUHelper::PickupPriority(item, {exclude, include}, false, true) == -1);
    CHECK(MUHelper::PickupPriority(item, {}, false, true) == 0);
    CHECK(MUHelper::PickupPriority(item, {}, true, true) == -1);
    include.slot = 2;
    CHECK_FALSE(MUHelper::Matches(include, item));
    include.slot = -1;
    include.ancient = 1;
    CHECK_FALSE(MUHelper::Matches(include, item));
}

TEST_CASE("Helper settings reject impossible rules, priorities and resource bounds [helper][policy]")
{
    MUHelper::HelperSettings settings;
    CHECK(MUHelper::ValidSettings(settings));
    settings.areaPriority = {0, 0, 2};
    CHECK_FALSE(MUHelper::ValidSettings(settings));
    settings = {};
    settings.lootRules.resize(65);
    CHECK_FALSE(MUHelper::ValidSettings(settings));
    settings = {};
    settings.emergencyStopPercent = 101;
    CHECK_FALSE(MUHelper::ValidSettings(settings));
    MUHelper::HelperLootRule rule;
    rule.minimumLevel = 10;
    rule.exactLevel = 3;
    CHECK_FALSE(MUHelper::ValidRule(rule));
    CHECK(MUHelper::CanSpendResource(100, 100, 80, 20));
    CHECK_FALSE(MUHelper::CanSpendResource(100, 100, 81, 20));
    CHECK_FALSE(MUHelper::CanSpendResource(0, 100, 1, 0));
    CHECK_FALSE(MUHelper::CanSpendResource(std::numeric_limits<double>::quiet_NaN(), 100, 1, 0));
}

TEST_CASE("General helper loot tiles reject nonfinite and off-map positions [helper][policy]")
{
    CHECK(MUHelper::ValidHelperTile(0, 0));
    CHECK(MUHelper::ValidHelperTile(255.99, 255.99));
    for (const double invalid :
         {-1.0, 256.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
    {
        CHECK_FALSE(MUHelper::ValidHelperTile(invalid, 5));
        CHECK_FALSE(MUHelper::ValidHelperTile(5, invalid));
    }
}

namespace
{
MUHelper::HelperProfileDocument Profiles()
{
    MUHelper::HelperProfileDocument document;
    document.owner = std::string("server\0account\0character", 24);
    document.selected = 2;
    document.profiles = {{{"Farming", "001122", {}}, {"Bossing", "aabbcc", {}}, {"Support", "ffeedd", {}}}};
    document.profiles[2].settings.manaPotion = true;
    return document;
}
} // namespace

TEST_CASE("Exactly three helper profiles round trip their names, selection and character owner [helper][profiles]")
{
    const auto before = Profiles();
    MUHelper::HelperProfileDocument after;
    std::string error;
    CHECK(MUHelper::DecodeProfiles(MUHelper::EncodeProfiles(before), after, error));
    CHECK(after.owner == before.owner);
    CHECK(after.selected == 2);
    CHECK(after.profiles.size() == 3);
    CHECK(after.profiles[1].name == "Bossing");
    CHECK(after.profiles[2].settings.manaPotion);
    CHECK(MUHelper::EncodeProfiles(after) == MUHelper::EncodeProfiles(before));
}

TEST_CASE("Corrupt, future and wrongly sized profile documents never replace the current document [helper][profiles]")
{
    const auto good = MUHelper::EncodeProfiles(Profiles());
    for (int mutation = 0; mutation < 5; ++mutation)
    {
        auto json = nlohmann::json::parse(good);
        if (mutation == 0)
            json["formatVersion"] = 99;
        if (mutation == 1)
            json["profiles"].erase(0);
        if (mutation == 2)
            json["selected"] = 3;
        if (mutation == 3)
            json["profiles"][0]["legacyPacket"] = "zz";
        if (mutation == 4)
            json["profiles"][0]["settings"]["manaReservePercent"] = 101;
        auto after = Profiles();
        std::string error;
        CHECK_FALSE(MUHelper::DecodeProfiles(json.dump(), after, error));
        CHECK_FALSE(error.empty());
        CHECK(MUHelper::EncodeProfiles(after) == good);
    }
    CHECK_FALSE(MUHelper::ValidProfileName(""));
    CHECK_FALSE(MUHelper::ValidProfileName("bad\nname"));
    CHECK_FALSE(MUHelper::ValidProfileName(std::string(1, static_cast<char>(255))));
}

TEST_CASE("A helper profile cannot cross server, account or character boundaries [helper][profiles]")
{
    const auto original = Profiles();
    const auto encoded = MUHelper::EncodeProfiles(original);
    for (const auto& owner :
         {std::string("other-server\0account\0character", 30), std::string("server\0other-account\0character", 30),
          std::string("server\0account\0other-character", 30)})
    {
        auto result = original;
        std::string error;
        CHECK_FALSE(MUHelper::DecodeProfilesForOwner(encoded, owner, result, error));
        CHECK(MUHelper::EncodeProfiles(result) == encoded);
    }
    MUHelper::HelperProfileDocument result;
    std::string error;
    CHECK(MUHelper::DecodeProfilesForOwner(encoded, original.owner, result, error));
}

TEST_CASE("Helper statistics exclude pauses and disconnect time, and count only active award packets [helper][stats]")
{
    MUHelper::HelperSessionStats stats;
    const MUHelper::HelperSessionStats::Clock::time_point origin{};
    stats.Start(origin);
    stats.Start(origin + std::chrono::seconds(1));
    stats.Award(100, false, true);
    stats.Award(30, true, false);
    stats.Pause(origin + std::chrono::seconds(10));
    stats.Pause(origin + std::chrono::seconds(500));
    stats.Award(900, false, true);
    CHECK(stats.Seconds(origin + std::chrono::seconds(1000)) == 10);
    stats.Start(origin + std::chrono::seconds(1000));
    CHECK(stats.Seconds(origin + std::chrono::seconds(1010)) == 20);
    CHECK(stats.Experience() == 100);
    CHECK(stats.MasterExperience() == 30);
    CHECK(stats.Kills() == 1);
    stats.PotionRequest();
    stats.Pickup(1);
    stats.Pickup(-1);
    CHECK(stats.PotionRequests() == 1);
    CHECK(stats.Pickups()[1] == 1);
    stats.Reset(origin + std::chrono::seconds(1010));
    CHECK(stats.Running());
    CHECK(stats.Experience() == 0);
    CHECK(stats.Seconds(origin + std::chrono::seconds(1011)) == 1);
}

TEST_CASE("Scarce inventory admits high priority without sacrificing reserved cells for defaults [helper][inventory]")
{
    MUHelper::HelperSettings settings;
    settings.reserveCells = 8;
    settings.scarcePriority = 5;
    CHECK(MUHelper::KeepsInventoryReserve(14, 6, 0, settings));
    CHECK_FALSE(MUHelper::KeepsInventoryReserve(13, 6, 4, settings));
    CHECK(MUHelper::KeepsInventoryReserve(6, 6, 5, settings));
    CHECK_FALSE(MUHelper::KeepsInventoryReserve(5, 6, 9, settings));
    CHECK_FALSE(MUHelper::KeepsInventoryReserve(0, 0, 9, settings));
}

TEST_CASE("Potion and emergency thresholds include the boundary but reject missing resource data [helper][survival]")
{
    CHECK(MUHelper::AtResourceThreshold(30, 100, 30));
    CHECK_FALSE(MUHelper::AtResourceThreshold(30.01, 100, 30));
    CHECK(MUHelper::AtResourceThreshold(0, 100, 30));
    CHECK_FALSE(MUHelper::AtResourceThreshold(0, 0, 30));
    CHECK_FALSE(MUHelper::AtResourceThreshold(-1, 100, 30));
    CHECK_FALSE(MUHelper::AtResourceThreshold(std::numeric_limits<double>::quiet_NaN(), 100, 30));
    CHECK_FALSE(MUHelper::AtResourceThreshold(1, std::numeric_limits<double>::infinity(), 30));
}

TEST_CASE("Helper experience counters saturate rather than wrapping after large awards [helper][stats]")
{
    MUHelper::HelperSessionStats stats;
    stats.Start({});
    stats.Award(std::numeric_limits<std::uint64_t>::max(), false, false);
    stats.Award(100, false, false);
    CHECK(stats.Experience() == std::numeric_limits<std::uint64_t>::max());
    CHECK(stats.MasterExperience() == 0);
    stats.Pause({});
    stats.Death();
    stats.PotionRequest();
    stats.Recovery();
    CHECK(stats.Deaths() == 0);
    CHECK(stats.PotionRequests() == 0);
    CHECK(stats.Recoveries() == 0);
}
