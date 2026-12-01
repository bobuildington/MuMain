#pragma once

#include "MUHelper/HelperProfileDocument.h"
#include "MUHelper/MuHelperData.h"

#include <filesystem>

namespace MUHelper
{
class HelperProfiles
{
public:
    // No password is part of the identity. A mismatch/corrupt file disables writes, never overwrites it.
    bool Open(std::string server, std::string account, std::string character, const ConfigData& legacy);
    bool Save(const ConfigData& config, std::string name);
    bool Select(int index);
    ConfigData Current() const;
    const HelperProfileDocument& Document() const
    {
        return m_document;
    }
    const std::string& Error() const
    {
        return m_error;
    }

private:
    bool LoadStoredDocument();
    bool Persist(const HelperProfileDocument& next);
    HelperProfileDocument m_document;
    std::filesystem::path m_path;
    std::string m_error;
    bool m_writable = false;
};
} // namespace MUHelper
