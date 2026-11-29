#pragma once

#include "MUHelper/HelperSettings.h"

#include <array>
#include <string>
#include <string_view>

namespace MUHelper
{
struct HelperProfileSnapshot
{
    std::string name;
    std::string legacyPacket;
    HelperSettings settings;
};

struct HelperProfileDocument
{
    static constexpr int Version = 2;
    static constexpr std::size_t Count = 3;
    std::string owner;
    int selected = 0;
    std::array<HelperProfileSnapshot, Count> profiles;
};

bool ValidProfileName(std::string_view name);
bool DecodeProfiles(std::string_view text, HelperProfileDocument& result, std::string& error);
bool DecodeProfilesForOwner(std::string_view text, std::string_view owner, HelperProfileDocument& result,
                            std::string& error);
std::string EncodeProfiles(const HelperProfileDocument& document);
} // namespace MUHelper
