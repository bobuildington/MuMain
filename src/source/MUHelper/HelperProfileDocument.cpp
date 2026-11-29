#include "MUHelper/HelperProfileDocument.h"

#include "json.hpp"

#include <algorithm>
#include <cctype>

namespace MUHelper
{
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(HelperLootRule, type, group, slot, minimumLevel, exactLevel, luck,
                                                excellent, ancient, priority, exclude)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(HelperSettings, lootRules, restrictToRules, reserveCells,
                                                scarcePriority, smartCombat, singlePriority, areaPriority,
                                                areaMonsterCount, manaReservePercent, agReservePercent, manaPotion,
                                                manaPotionPercent, potionIntervalMs, emergencyStopPercent)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HelperProfileSnapshot, name, legacyPacket, settings)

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
