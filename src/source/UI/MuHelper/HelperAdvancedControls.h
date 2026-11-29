#pragma once

#include "MUHelper/HelperProfiles.h"
#include "UI/RmlBridge/RmlThemedView.h"

#include <functional>
#include <map>
#include <array>
#include <chrono>

namespace UI::MuHelper
{
class HelperAdvancedControls
{
public:
    void Bind(Rml::DataModelConstructor& constructor, std::function<bool()> commit,
              std::function<void(const MUHelper::ConfigData&)> apply,
              std::function<void(const Rml::String&)> markDirty);
    MUHelper::ConfigData Load(const MUHelper::ConfigData& legacy);
    void Stage(const MUHelper::ConfigData& config);
    bool Save(MUHelper::ConfigData& config);
    void Update();

private:
    struct Choice
    {
        int id = -1;
        Rml::String text;
    };
    template <typename T> void BindValue(Rml::DataModelConstructor& constructor, const Rml::String& name, T* value)
    {
        constructor.Bind(name, value);
        m_boundFields.push_back(name);
    }
    void BindChoices(Rml::DataModelConstructor& constructor);
    void BindProfileFields(Rml::DataModelConstructor& constructor);
    void BindLootFields(Rml::DataModelConstructor& constructor);
    void BindRuleEvents(Rml::DataModelConstructor& constructor);
    void ResetRule();
    void EditRule(int index);
    void BindEvents(Rml::DataModelConstructor& constructor);
    void BindLabels(Rml::DataModelConstructor& constructor);
    void BindDropdownEvents(Rml::DataModelConstructor& constructor);
    void BindDropdowns(Rml::DataModelConstructor& constructor);
    void RegisterNumericDropdowns(Rml::DataModelConstructor& constructor);
    void RegisterDropdown(Rml::DataModelConstructor& constructor, const std::string& key, int& value,
                          std::vector<Choice>& choices);
    void Choose(const std::string& key, int value);
    void SyncDropdownLabels();
    void SearchItems();
    void SyncRules();
    void AddRule();
    bool ResolveSelection(MUHelper::HelperLootRule& rule);
    void Switch(int index);
    void Dirty();
    void Fail();
    MUHelper::HelperProfiles m_profiles;
    MUHelper::HelperSettings m_settings;
    MUHelper::HelperLootRule m_rule;
    std::function<void(const Rml::String&)> m_markDirty;
    std::vector<Rml::String> m_boundFields;
    std::function<bool()> m_commit;
    std::function<void(const MUHelper::ConfigData&)> m_apply;
    Rml::String m_profileName, m_status, m_search, m_previousSearch, m_ruleAction, m_xpRate, m_masterRate;
    std::vector<Choice> m_items, m_rules;
    std::vector<int> m_searchTypes;
    struct Dropdown
    {
        int* value = nullptr;
        std::vector<Choice>* choices = nullptr;
        Rml::String display;
    };
    std::map<std::string, Dropdown> m_dropdowns;
    std::map<std::string, std::vector<Choice>> m_staticChoices;
    Rml::String m_openDropdown;
    std::map<std::string, Rml::String> m_labels;
    int m_page = 0;
    int m_ruleIndex = -1;
    int m_selectedProfile = 0;
    std::array<Rml::String, 3> m_profileNames;
    bool m_searchTruncated = false;
    bool m_moreOptions = false;
    std::chrono::steady_clock::time_point m_nextRates{};
};
} // namespace UI::MuHelper
