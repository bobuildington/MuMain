#include "stdafx.h"
#include "MUHelper/HelperProfiles.h"

#include "Core/Platform/UserFolder.h"
#include "Data/DataHandler/TextFile.h"

#include <cstdint>
#include <sstream>
#include <span>

namespace MUHelper
{
namespace
{
std::string Pack(const ConfigData& config)
{
    PRECEIVE_MUHELPER_DATA packet{};
    ConfigDataSerDe::Serialize(config, packet);
    constexpr char Hex[] = "0123456789abcdef";
    std::string result;
    result.reserve(sizeof(packet) * 2);
    for (const auto byte : std::span(reinterpret_cast<const unsigned char*>(&packet), sizeof(packet)))
    {
        result += Hex[byte >> 4];
        result += Hex[byte & 15];
    }
    return result;
}

bool Unpack(const HelperProfileSnapshot& profile, ConfigData& config)
{
    PRECEIVE_MUHELPER_DATA packet{};
    if (profile.legacyPacket.size() != sizeof(packet) * 2)
        return false;
    auto* bytes = reinterpret_cast<unsigned char*>(&packet);
    for (std::size_t i = 0; i < sizeof(packet); ++i)
        bytes[i] = static_cast<unsigned char>(std::stoul(profile.legacyPacket.substr(i * 2, 2), nullptr, 16));
    ConfigData decoded;
    ConfigDataSerDe::Deserialize(packet, decoded);
    const auto validSkill = [](std::uint32_t skill) { return skill < MAX_SKILLS; };
    if (!std::all_of(decoded.aiSkill.begin(), decoded.aiSkill.end(), validSkill) ||
        !std::all_of(decoded.aiBuff.begin(), decoded.aiBuff.end(), validSkill) || decoded.iPotionThreshold > 100 ||
        decoded.iHealThreshold > 100 || decoded.iHealPartyThreshold > 100)
        return false;
    decoded.advanced = profile.settings;
    config = std::move(decoded);
    return true;
}

std::string FileKey(std::string_view owner)
{
    // Filename only. The full identity is checked after loading, so a collision cannot share settings.
    constexpr std::uint64_t FnvOffsetBasis = 14695981039346656037ULL;
    constexpr std::uint64_t FnvPrime = 1099511628211ULL;
    std::uint64_t hash = FnvOffsetBasis;
    for (const unsigned char c : owner)
        hash = (hash ^ c) * FnvPrime;
    std::ostringstream out;
    out << std::hex << hash;
    return out.str() + ".json";
}
} // namespace

bool HelperProfiles::Open(std::string server, std::string account, std::string character, const ConfigData& legacy)
{
    const std::string owner = server + '\0' + account + '\0' + character;
    if (m_document.owner == owner && !m_path.empty())
        return m_writable;
    m_document = {};
    m_document.owner = owner;
    m_document.profiles = {{{"Farming", Pack(legacy), legacy.advanced},
                            {"Bossing", Pack(legacy), legacy.advanced},
                            {"Support", Pack(legacy), legacy.advanced}}};
    m_error.clear();
    m_writable = false;
    if (server.empty() || account.empty() || character.empty())
    {
        m_path.clear();
        m_error = "A complete server/account/character identity is required";
        return false;
    }
    m_path = Core::Platform::UserFolder() / "helper-profiles" / FileKey(owner);
    std::error_code error;
    if (!std::filesystem::exists(m_path, error))
    {
        if (error)
        {
            m_error = "Cannot inspect helper profile storage";
            return false;
        }
        m_writable = true;
        return true;
    }
    return LoadStoredDocument();
}

bool HelperProfiles::LoadStoredDocument()
{
    std::error_code error;
    constexpr std::uintmax_t MaximumProfileBytes = 256 * 1024;
    const auto size = std::filesystem::file_size(m_path, error);
    if (error || size > MaximumProfileBytes)
    {
        m_error = "Helper profile file cannot be read safely; left intact";
        return false;
    }
    const auto text = Data::ReadTextFile(m_path);
    const auto& owner = m_document.owner;
    HelperProfileDocument loaded;
    if (!text || !DecodeProfilesForOwner(*text, owner, loaded, m_error))
    {
        if (m_error.empty())
            m_error = "Cannot read this character's profiles; existing file left intact";
        return false;
    }
    ConfigData check;
    for (const auto& profile : loaded.profiles)
        if (!Unpack(profile, check))
        {
            m_error = "Invalid legacy helper settings or packet size; file left intact";
            return false;
        }
    m_document = std::move(loaded);
    m_writable = true;
    return true;
}

bool HelperProfiles::Persist(const HelperProfileDocument& next)
{
    if (!m_writable)
        return false;
    if (!Data::WriteTextFile(m_path, EncodeProfiles(next), m_error))
        return false;
    m_document = next;
    m_error.clear();
    Core::Platform::UserFilesChanged();
    return true;
}

bool HelperProfiles::Save(const ConfigData& config, std::string name)
{
    if (!ValidProfileName(name) || !ValidSettings(config.advanced))
    {
        m_error = "Invalid profile name or settings";
        return false;
    }
    auto next = m_document;
    next.profiles[next.selected] = {std::move(name), Pack(config), config.advanced};
    ConfigData check;
    if (!Unpack(next.profiles[next.selected], check))
    {
        m_error = "Invalid legacy helper settings; profile left intact";
        return false;
    }
    return Persist(next);
}

bool HelperProfiles::Select(int index)
{
    if (index < 0 || index >= static_cast<int>(HelperProfileDocument::Count))
        return false;
    auto next = m_document;
    next.selected = index;
    return Persist(next);
}

ConfigData HelperProfiles::Current() const
{
    ConfigData result;
    (void)Unpack(m_document.profiles[m_document.selected], result);
    return result;
}
} // namespace MUHelper
