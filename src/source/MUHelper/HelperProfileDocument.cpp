#include "MUHelper/HelperProfileDocument.h"

#include "json.hpp"

#include <algorithm>
#include <cctype>

namespace MUHelper
{
void to_json(nlohmann::json& json, const HelperLootRule& value)
{
    json = {{"type", value.type},
            {"group", value.group},
            {"slot", value.slot},
            {"minimumLevel", value.minimumLevel},
            {"exactLevel", value.exactLevel},
            {"luck", value.luck},
            {"excellent", value.excellent},
            {"ancient", value.ancient},
            {"priority", value.priority},
            {"exclude", value.exclude}};
}

void from_json(const nlohmann::json& json, HelperLootRule& value)
{
    const HelperLootRule defaults;
    value.type = json.value("type", defaults.type);
    value.group = json.value("group", defaults.group);
    value.slot = json.value("slot", defaults.slot);
    value.minimumLevel = json.value("minimumLevel", defaults.minimumLevel);
    value.exactLevel = json.value("exactLevel", defaults.exactLevel);
    value.luck = json.value("luck", defaults.luck);
    value.excellent = json.value("excellent", defaults.excellent);
    value.ancient = json.value("ancient", defaults.ancient);
    value.priority = json.value("priority", defaults.priority);
    value.exclude = json.value("exclude", defaults.exclude);
}

void to_json(nlohmann::json& json, const HelperSettings& value)
{
    json = {{"lootRules", value.lootRules},
            {"restrictToRules", value.restrictToRules},
            {"reserveCells", value.reserveCells},
            {"scarcePriority", value.scarcePriority},
            {"smartCombat", value.smartCombat},
            {"singlePriority", value.singlePriority},
            {"areaPriority", value.areaPriority},
            {"areaMonsterCount", value.areaMonsterCount},
            {"manaReservePercent", value.manaReservePercent},
            {"agReservePercent", value.agReservePercent},
            {"manaPotion", value.manaPotion},
            {"manaPotionPercent", value.manaPotionPercent},
            {"potionIntervalMs", value.potionIntervalMs},
            {"emergencyStopPercent", value.emergencyStopPercent}};
}

void from_json(const nlohmann::json& json, HelperSettings& value)
{
    const HelperSettings defaults;
    value.lootRules = json.value("lootRules", defaults.lootRules);
    value.restrictToRules = json.value("restrictToRules", defaults.restrictToRules);
    value.reserveCells = json.value("reserveCells", defaults.reserveCells);
    value.scarcePriority = json.value("scarcePriority", defaults.scarcePriority);
    value.smartCombat = json.value("smartCombat", defaults.smartCombat);
    value.singlePriority = json.value("singlePriority", defaults.singlePriority);
    value.areaPriority = json.value("areaPriority", defaults.areaPriority);
    value.areaMonsterCount = json.value("areaMonsterCount", defaults.areaMonsterCount);
    value.manaReservePercent = json.value("manaReservePercent", defaults.manaReservePercent);
    value.agReservePercent = json.value("agReservePercent", defaults.agReservePercent);
    value.manaPotion = json.value("manaPotion", defaults.manaPotion);
    value.manaPotionPercent = json.value("manaPotionPercent", defaults.manaPotionPercent);
    value.potionIntervalMs = json.value("potionIntervalMs", defaults.potionIntervalMs);
    value.emergencyStopPercent = json.value("emergencyStopPercent", defaults.emergencyStopPercent);
}

void to_json(nlohmann::json& json, const HelperProfileSnapshot& value)
{
    json = {{"name", value.name}, {"legacyPacket", value.legacyPacket}, {"settings", value.settings}};
}

void from_json(const nlohmann::json& json, HelperProfileSnapshot& value)
{
    json.at("name").get_to(value.name);
    json.at("legacyPacket").get_to(value.legacyPacket);
    json.at("settings").get_to(value.settings);
}

bool ValidProfileName(std::string_view name)
{
    constexpr std::size_t MaximumNameBytes = 48;
    if (name.empty() || name.size() > MaximumNameBytes || name.front() == ' ' || name.back() == ' ')
        return false;
    if (!std::all_of(name.begin(), name.end(), [](unsigned char c) { return c >= 32 && c != 127; }))
        return false;
    try
    {
        // The JSON encoder rejects malformed UTF-8 before it can reach persistent storage.
        (void)nlohmann::json(name).dump();
        return true;
    }
    catch (const nlohmann::json::exception&)
    {
        return false;
    }
}

namespace
{
bool ValidSnapshot(const HelperProfileSnapshot& profile)
{
    constexpr std::size_t MaximumPacketHex = 2048;
    return ValidProfileName(profile.name) && ValidSettings(profile.settings) && !profile.legacyPacket.empty() &&
           profile.legacyPacket.size() <= MaximumPacketHex && profile.legacyPacket.size() % 2 == 0 &&
           std::all_of(profile.legacyPacket.begin(), profile.legacyPacket.end(),
                       [](unsigned char c) { return std::isxdigit(c) != 0; });
}
} // namespace

bool DecodeProfiles(std::string_view text, HelperProfileDocument& result, std::string& error)
{
    constexpr std::size_t MaximumDocumentBytes = 256 * 1024;
    try
    {
        if (text.size() > MaximumDocumentBytes)
            throw std::runtime_error("Profile file exceeds the size limit");
        const auto json = nlohmann::json::parse(text);
        if (json.at("formatVersion") != HelperProfileDocument::Version)
            throw std::runtime_error("Unsupported helper profile version; file left intact");
        HelperProfileDocument next;
        next.owner = json.at("owner").get<std::string>();
        next.selected = json.at("selected").get<int>();
        const auto& profiles = json.at("profiles");
        if (!profiles.is_array() || profiles.size() != HelperProfileDocument::Count || next.selected < 0 ||
            next.selected >= static_cast<int>(HelperProfileDocument::Count))
            throw std::runtime_error("Expected exactly three profiles and a valid selection");
        for (std::size_t i = 0; i < next.profiles.size(); ++i)
        {
            next.profiles[i] = profiles.at(i).get<HelperProfileSnapshot>();
            if (!ValidSnapshot(next.profiles[i]))
                throw std::runtime_error("Invalid helper profile values; file left intact");
        }
        result = std::move(next);
        error.clear();
        return true;
    }
    catch (const std::exception& exception)
    {
        error = exception.what();
        return false;
    }
}

std::string EncodeProfiles(const HelperProfileDocument& document)
{
    return nlohmann::json{{"formatVersion", HelperProfileDocument::Version},
                          {"owner", document.owner},
                          {"selected", document.selected},
                          {"profiles", document.profiles}}
               .dump(2) +
           "\n";
}

bool DecodeProfilesForOwner(std::string_view text, std::string_view owner, HelperProfileDocument& result,
                            std::string& error)
{
    HelperProfileDocument next;
    if (!DecodeProfiles(text, next, error))
        return false;
    if (next.owner != owner)
    {
        error = "Profile belongs to a different server, account or character; file left intact";
        return false;
    }
    result = std::move(next);
    return true;
}
} // namespace MUHelper
