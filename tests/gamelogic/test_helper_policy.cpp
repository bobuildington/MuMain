#include "doctest.h"

#include "MUHelper/HelperLootRule.h"
#include "MUHelper/HelperProfileDocument.h"
#include "MUHelper/HelperSettings.h"
#include "MUHelper/HelperExperienceRates.h"
#include "json.hpp"

#include <algorithm>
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

TEST_CASE("All Grand Soul lookup identities require plus three AND Luck, including the shield [helper][policy]")
{
    MUHelper::HelperLootRule rule;
    rule.types = {6 * 512 + 15, 7 * 512 + 18, 8 * 512 + 18, 9 * 512 + 18, 10 * 512 + 18, 11 * 512 + 18};
    rule.label = "Grand Soul";
    rule.minimumLevel = 3;
    rule.luck = 1;
    REQUIRE(MUHelper::ValidRule(rule));
    for (const int type : rule.types)
        for (int level = 0; level <= 15; ++level)
            for (const bool luck : {false, true})
            {
                MUHelper::HelperLootItem item{type, type / 512, 0, level, luck, false, false};
                CHECK(MUHelper::Matches(rule, item) == (level >= 3 && luck));
                CHECK((MUHelper::PickupPriority(item, {rule}, false, true) >= 0) == (level >= 3 && luck));
            }
    CHECK_FALSE(MUHelper::Matches(rule, {8 * 512 + 19, 8, 3, 15, true, true, true}));
    CHECK(MUHelper::PickupPriority({14 * 512 + 13, 14, -1, 0, false, false, false}, {rule}, false, true) == 0);
}

TEST_CASE("Loot options combine with item identity and exclusions without enabling combat changes [helper][policy]")
{
    MUHelper::HelperLootRule rule;
    rule.type = 8 * 512 + 18;
    rule.luck = 1;
    rule.excellent = 1;
    rule.ancient = 0;
    const MUHelper::HelperLootItem good{rule.type, 8, 3, 4, true, true, false};
    CHECK(MUHelper::Matches(rule, good));
    auto item = good;
    item.excellent = false;
    CHECK_FALSE(MUHelper::Matches(rule, item));
    CHECK(MUHelper::PickupPriority(item, {rule}, false, true) == -1);
    item = good;
    item.ancient = true;
    CHECK_FALSE(MUHelper::Matches(rule, item));
    auto excluded = rule;
    excluded.exclude = true;
    CHECK(MUHelper::PickupPriority(good, {rule, excluded}, false, true) == -1);
}

TEST_CASE("Loot settings validate bounded identities and existing legacy selectors [helper][policy]")
{
    MUHelper::HelperSettings settings;
    CHECK(MUHelper::ValidSettings(settings));
    MUHelper::HelperLootRule rule;
    rule.types = {1, 2};
    CHECK(MUHelper::ValidRule(rule));
    rule.types = {2, 1};
    CHECK_FALSE(MUHelper::ValidRule(rule));
    rule.types = {1, 1};
    CHECK_FALSE(MUHelper::ValidRule(rule));
    rule.types = {-1};
    CHECK_FALSE(MUHelper::ValidRule(rule));
    rule.types = {8192};
    CHECK_FALSE(MUHelper::ValidRule(rule));
    rule.types.clear();
    rule.minimumLevel = 16;
    CHECK_FALSE(MUHelper::ValidRule(rule));
    settings.lootRules.resize(65);
    CHECK_FALSE(MUHelper::ValidSettings(settings));
}

namespace
{
MUHelper::HelperProfileDocument Profiles()
{
    MUHelper::HelperProfileDocument document;
    document.owner = std::string("server\0account\0character", 24);
    document.selected = 2;
    document.profiles = {{{"Farming", "001122", {}}, {"Bossing", "aabbcc", {}}, {"Support", "ffeedd", {}}}};
    MUHelper::HelperLootRule rule;
    rule.type = 4114;
    rule.minimumLevel = 3;
    document.profiles[2].settings.lootRules = {rule};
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
    REQUIRE(after.profiles[2].settings.lootRules.size() == 1);
    CHECK(after.profiles[2].settings.lootRules[0].minimumLevel == 3);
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
            json["profiles"][0]["settings"]["lootRules"] = nlohmann::json::array({{{"minimumLevel", 16}}});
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

TEST_CASE("Existing profile loot survives while retired combat options are discarded [helper][profiles]")
{
    auto document = Profiles();
    MUHelper::HelperLootRule rule;
    rule.types = {6 * 512 + 15, 8 * 512 + 18};
    rule.label = "Grand Soul";
    rule.minimumLevel = 3;
    rule.luck = 1;
    document.profiles[0].settings.lootRules = {rule};
    auto json = nlohmann::json::parse(MUHelper::EncodeProfiles(document));
    json["formatVersion"] = 1;
    json["profiles"][0]["settings"]["smartCombat"] = true;
    json["profiles"][0]["settings"]["emergencyStopPercent"] = 50;
    MUHelper::HelperProfileDocument decoded;
    std::string error;
    REQUIRE(MUHelper::DecodeProfiles(json.dump(), decoded, error));
    REQUIRE(decoded.profiles[0].settings.lootRules.size() == 1);
    CHECK(decoded.profiles[0].settings.lootRules[0].types == rule.types);
    CHECK(decoded.profiles[0].settings.lootRules[0].luck == 1);
    const auto encoded = MUHelper::EncodeProfiles(decoded);
    CHECK(nlohmann::json::parse(encoded)["formatVersion"] == 2);
    CHECK(encoded.find("smartCombat") == std::string::npos);
    CHECK(encoded.find("emergencyStopPercent") == std::string::npos);
}

TEST_CASE("Helper shows only normal and master XP rates during an active run [helper][rates]")
{
    MUHelper::HelperExperienceRates rates;
    const auto start = MUHelper::HelperExperienceRates::Clock::time_point{};
    rates.Award(100, false);
    CHECK(rates.PerHour(false, start) == 0);
    rates.Start(start);
    rates.Award(3600, false);
    rates.Award(1800, true);
    const auto minute = start + std::chrono::seconds(60);
    CHECK(rates.PerHour(false, minute) == 216000);
    CHECK(rates.PerHour(true, minute) == 108000);
    rates.Pause(minute);
    rates.Award(100000, false);
    CHECK(rates.PerHour(false, minute + std::chrono::hours(1)) == 216000);
    rates.Start(minute + std::chrono::hours(1));
    CHECK(rates.PerHour(false, minute + std::chrono::hours(1)) == 0);
}

TEST_CASE("XP rates clamp startup time and saturate extreme awards [helper][rates]")
{
    MUHelper::HelperExperienceRates rates;
    const auto start = MUHelper::HelperExperienceRates::Clock::time_point{};
    rates.Start(start);
    rates.Award(10, false);
    CHECK(rates.PerHour(false, start) == 36000);
    rates.Award(std::numeric_limits<std::uint64_t>::max(), true);
    rates.Award(100, true);
    CHECK(rates.PerHour(true, start) == std::numeric_limits<std::uint64_t>::max());
    CHECK(rates.PerHour(true, start + std::chrono::hours(1)) == std::numeric_limits<std::uint64_t>::max());
    CHECK(rates.PerHour(true, start + std::chrono::hours(2)) > 0);
    CHECK(rates.PerHour(true, start + std::chrono::hours(2)) < std::numeric_limits<std::uint64_t>::max());
    rates.Reset();
    CHECK(rates.PerHour(true, start) == 0);
}
