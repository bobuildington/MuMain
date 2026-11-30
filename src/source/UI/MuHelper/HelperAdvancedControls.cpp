#include "stdafx.h"
#include "UI/MuHelper/HelperAdvancedControls.h"

#include "Core/Text/Utf8.h"
#include "Data/GameConfig/GameConfig.h"
#include "Data/GameData/ItemData/ItemDatabase.h"
#include "Engine/Object/ZzzCharacter.h"
#include "I18N/All.h"
#include "MUHelper/MuHelper.h"
#include "UI/MuHelper/MuHelperShared.h"

#include <algorithm>
#include <cctype>

namespace UI::MuHelper
{
namespace
{
std::string Fold(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

} // namespace

void HelperAdvancedControls::Dirty()
{
    SyncDropdownLabels();
    if (m_markDirty)
        for (const auto& field : m_boundFields)
            m_markDirty(field);
}

void HelperAdvancedControls::Fail()
{
    m_status = Core::Text::ToUtf8(I18N::Game::HelperInvalidSettings);
    if (!m_profiles.Error().empty())
        m_status += " " + m_profiles.Error();
    Dirty();
}

void HelperAdvancedControls::Stage(const MUHelper::ConfigData& config)
{
    m_settings = config.advanced;
    m_openDropdown.clear();
    m_selectedProfile = m_profiles.Document().selected;
    m_profileName = m_profiles.Document().profiles[m_selectedProfile].name;
    for (std::size_t index = 0; index < m_profileNames.size(); ++index)
        m_profileNames[index] = m_profiles.Document().profiles[index].name;
    ResetRule();
    SyncRules();
    Dirty();
}

MUHelper::ConfigData HelperAdvancedControls::Load(const MUHelper::ConfigData& legacy)
{
    if (!Hero || !CharacterAttribute)
        return legacy;
    const auto& configuration = GameConfig::GetInstance();
    const auto owner = m_profiles.Document().owner;
    const bool loaded = m_profiles.Open(Core::Text::ToUtf8(configuration.GetServerIP().c_str()) + ":" +
                                            std::to_string(configuration.GetServerPort()),
                                        Core::Text::ToUtf8(LogInID), Core::Text::ToUtf8(Hero->ID), legacy);
    if (owner != m_profiles.Document().owner)
        MUHelper::g_MuHelper.ExperienceRates().Reset();
    auto config = loaded ? m_profiles.Current() : legacy;
    Stage(config);
    if (!loaded)
        Fail();
    return config;
}

bool HelperAdvancedControls::Save(MUHelper::ConfigData& config)
{
    config.advanced = m_settings;
    if (!m_profiles.Save(config, m_profileName))
    {
        Fail();
        return false;
    }
    m_profileNames[m_selectedProfile] = m_profileName;
    m_status = Core::Text::ToUtf8(I18N::Game::HelperSaved);
    Dirty();
    return true;
}

void HelperAdvancedControls::Switch(int index)
{
    if (index == m_selectedProfile)
        return;
    if (MUHelper::g_MuHelper.IsActive())
    {
        m_status = Core::Text::ToUtf8(I18N::Game::HelperStopBeforeSwitch);
        Dirty();
        return;
    }
    if (index < 0 || index >= static_cast<int>(MUHelper::HelperProfileDocument::Count) || !m_commit())
        return;
    if (!m_profiles.Select(index))
    {
        Fail();
        return;
    }
    const auto config = m_profiles.Current();
    Stage(config);
    m_apply(config);
}

void HelperAdvancedControls::SearchItems()
{
    constexpr std::size_t MaximumSearchMatches = 200;
    m_items.clear();
    m_searchTypes.clear();
    m_items.push_back({-2, Core::Text::ToUtf8(I18N::Game::HelperAllSearchMatches)});
    m_searchTruncated = false;
    const auto search = Fold(m_search);
    for (const auto& item : g_ItemDatabase.GetAllSlots())
    {
        if (!item.Exists())
            continue;
        const auto name = Core::Text::ToUtf8(item.name.c_str());
        if (!search.empty() && Fold(name).find(search) == std::string::npos)
            continue;
        if (m_items.size() > MaximumSearchMatches)
        {
            m_searchTruncated = true;
            break;
        }
        const int type = item.group * MAX_ITEM_INDEX + item.number;
        m_items.push_back({type, name});
        m_searchTypes.push_back(type);
    }
    if (m_rule.type == -3)
        m_items.push_back({-3, m_rule.label});
    else if (m_rule.type >= 0 && std::none_of(m_items.begin(), m_items.end(),
                                              [this](const Choice& choice) { return choice.id == m_rule.type; }))
        if (const auto* selected = g_ItemDatabase.Find(m_rule.type))
            m_items.push_back({m_rule.type, Core::Text::ToUtf8(selected->name.c_str())});
    m_previousSearch = m_search;
    Dirty();
}

void HelperAdvancedControls::SyncRules()
{
    m_rules.clear();
    for (std::size_t index = 0; index < m_settings.lootRules.size(); ++index)
    {
        const auto& rule = m_settings.lootRules[index];
        const auto* item = g_ItemDatabase.Find(rule.type);
        const std::string identity =
            !rule.types.empty() ? rule.label + " (" + std::to_string(rule.types.size()) + ")"
            : item              ? Core::Text::ToUtf8(item->name.c_str())
                                : (rule.group >= 0 ? std::string("[") + std::to_string(rule.group) + ",*]" : "*");
        const auto verb = rule.exclude ? I18N::Game::HelperExclude : I18N::Game::HelperInclude;
        std::string summary = Core::Text::ToUtf8(verb) + " " + identity + (rule.exactLevel >= 0 ? " = +" : " >= +") +
                              std::to_string(rule.exactLevel >= 0 ? rule.exactLevel : rule.minimumLevel);
        const auto option = [&summary](const wchar_t* label, int requirement)
        {
            if (requirement >= 0)
                summary += " / " + Core::Text::ToUtf8(label) + ": " +
                           Core::Text::ToUtf8(requirement ? I18N::Game::HelperRequired : I18N::Game::HelperAbsent);
        };
        option(I18N::Game::HelperLuck, rule.luck);
        option(I18N::Game::HelperExcellent, rule.excellent);
        option(I18N::Game::HelperAncient, rule.ancient);
        m_rules.push_back({static_cast<int>(index), std::move(summary)});
    }
    Dirty();
}

void HelperAdvancedControls::AddRule()
{
    if (m_search != m_previousSearch || m_items.empty())
        SearchItems();
    auto rule = m_rule;
    if (!ResolveSelection(rule))
        return;
    if (!MUHelper::ValidRule(rule) || (rule.type >= 0 && !g_ItemDatabase.Find(rule.type)))
    {
        Fail();
        return;
    }
    if (m_ruleIndex >= 0 && m_ruleIndex < static_cast<int>(m_settings.lootRules.size()))
        m_settings.lootRules[m_ruleIndex] = std::move(rule);
    else if (m_settings.lootRules.size() < 64)
        m_settings.lootRules.push_back(std::move(rule));
    else
    {
        Fail();
        return;
    }
    ResetRule();
    SyncRules();
}

bool HelperAdvancedControls::ResolveSelection(MUHelper::HelperLootRule& rule)
{
    if (rule.type == -2)
    {
        if (m_search.empty() || m_searchTruncated)
        {
            m_status = Core::Text::ToUtf8(I18N::Game::HelperNarrowSearch);
            Dirty();
            return false;
        }
        rule.types = m_searchTypes;
        std::sort(rule.types.begin(), rule.types.end());
        rule.types.erase(std::unique(rule.types.begin(), rule.types.end()), rule.types.end());
        rule.label = m_search;
        rule.type = -1;
        if (rule.types.empty())
        {
            Fail();
            return false;
        }
    }
    if (rule.type == -3)
    {
        if (rule.types.empty())
        {
            Fail();
            return false;
        }
        rule.type = -1;
    }
    return true;
}

void HelperAdvancedControls::Update()
{
    if (m_search != m_previousSearch || m_items.empty())
        SearchItems();
    const auto now = std::chrono::steady_clock::now();
    if (now < m_nextRates)
        return;
    m_nextRates = now + std::chrono::seconds(1);
    const auto& rates = MUHelper::g_MuHelper.ExperienceRates();
    m_xpRate = std::to_string(rates.PerHour(false, now));
    m_masterRate = std::to_string(rates.PerHour(true, now));
    if (m_markDirty)
    {
        m_markDirty("adv_xp_rate");
        m_markDirty("adv_master_rate");
    }
}

void HelperAdvancedControls::Bind(Rml::DataModelConstructor& c, std::function<bool()> commit,
                                  std::function<void(const MUHelper::ConfigData&)> apply,
                                  std::function<void(const Rml::String&)> markDirty)
{
    m_commit = std::move(commit);
    m_apply = std::move(apply);
    // The owner binder clears its handle on every model teardown, including failed rebuilds.
    // Never retain a second raw Rml handle beyond that lifecycle.
    m_markDirty = std::move(markDirty);
    m_boundFields.clear();
    BindChoices(c);
    BindProfileFields(c);
    BindLootFields(c);
    BindEvents(c);
    BindLabels(c);
    BindDropdowns(c);
    BindDropdownEvents(c);
}

void HelperAdvancedControls::BindChoices(Rml::DataModelConstructor& c)
{
    auto choice = c.RegisterStruct<Choice>();
    choice.RegisterMember("id", &Choice::id);
    choice.RegisterMember("text", &Choice::text);
    c.RegisterArray<std::vector<Choice>>();
}

void HelperAdvancedControls::BindProfileFields(Rml::DataModelConstructor& c)
{
    BindValue(c, "adv_name", &m_profileName);
    BindValue(c, "adv_xp_rate", &m_xpRate);
    BindValue(c, "adv_master_rate", &m_masterRate);
    BindValue(c, "adv_more", &m_moreOptions);
    BindValue(c, "adv_selected_profile", &m_selectedProfile);
    for (std::size_t index = 0; index < m_profileNames.size(); ++index)
        BindValue(c, "adv_profile_" + std::to_string(index), &m_profileNames[index]);
    BindValue(c, "adv_status", &m_status);
    BindValue(c, "adv_search", &m_search);
    BindValue(c, "adv_items", &m_items);
    BindValue(c, "adv_rules", &m_rules);
}

void HelperAdvancedControls::BindLootFields(Rml::DataModelConstructor& c)
{
    BindValue(c, "adv_rule_index", &m_ruleIndex);
    BindValue(c, "adv_action", &m_ruleAction);
    BindValue(c, "adv_type", &m_rule.type);
    BindValue(c, "adv_minimum", &m_rule.minimumLevel);
    BindValue(c, "adv_luck", &m_rule.luck);
    BindValue(c, "adv_excellent", &m_rule.excellent);
    BindValue(c, "adv_ancient", &m_rule.ancient);
    BindValue(c, "adv_exclude", &m_rule.exclude);
}

void HelperAdvancedControls::BindEvents(Rml::DataModelConstructor& c)
{
    c.BindEventCallback("advanced_profile",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() == 1)
                                Switch(args[0].Get<int>(-1));
                        });
    c.BindEventCallback("advanced_page",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() != 1)
                                return;
                            const int page = args[0].Get<int>(-1);
                            if (page < 0 || page > 1)
                                return;
                            m_page = page;
                            m_openDropdown.clear();
                            Dirty();
                        });
    c.BindEventCallback("advanced_save",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { m_commit(); });
    BindRuleEvents(c);
}

void HelperAdvancedControls::BindRuleEvents(Rml::DataModelConstructor& c)
{
    c.BindEventCallback("advanced_add",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { AddRule(); });
    c.BindEventCallback("advanced_new",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        {
                            ResetRule();
                            Dirty();
                        });
    c.BindEventCallback("advanced_edit",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() == 1)
                                EditRule(args[0].Get<int>(-1));
                        });
    c.BindEventCallback("advanced_remove",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        {
                            if (m_ruleIndex >= 0 && m_ruleIndex < static_cast<int>(m_settings.lootRules.size()))
                                m_settings.lootRules.erase(m_settings.lootRules.begin() + m_ruleIndex);
                            ResetRule();
                            SyncRules();
                        });
    c.BindEventCallback("advanced_toggle",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() != 1)
                                return;
                            const auto key = args[0].Get<Rml::String>();
                            if (key == "exclude")
                                m_rule.exclude = !m_rule.exclude;
                            else if (key == "more")
                                m_moreOptions = !m_moreOptions;
                            Dirty();
                        });
}

void HelperAdvancedControls::ResetRule()
{
    m_items.clear();
    m_rule = {};
    m_moreOptions = false;
    m_rule.type = -2;
    m_ruleIndex = -1;
    m_ruleAction = Core::Text::ToUtf8(I18N::Game::HelperAddRule);
}

void HelperAdvancedControls::EditRule(int index)
{
    if (index < 0 || index >= static_cast<int>(m_settings.lootRules.size()))
        return;
    m_ruleIndex = index;
    m_rule = m_settings.lootRules[index];
    m_moreOptions = m_rule.excellent >= 0 || m_rule.ancient >= 0 || m_rule.exclude;
    if (!m_rule.types.empty())
        m_rule.type = -3;
    m_ruleAction = Core::Text::ToUtf8(I18N::Game::HelperUpdateRule);
    SearchItems();
}

void HelperAdvancedControls::BindDropdownEvents(Rml::DataModelConstructor& c)
{
    c.BindEventCallback("advanced_dropdown",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() != 1)
                                return;
                            const auto key = args[0].Get<Rml::String>();
                            if (!m_dropdowns.contains(key))
                                return;
                            m_openDropdown = m_openDropdown == key ? "" : key;
                            Dirty();
                        });
    c.BindEventCallback("advanced_choose",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() == 2)
                                Choose(args[0].Get<Rml::String>(), args[1].Get<int>(-2));
                        });
}

void HelperAdvancedControls::RegisterDropdown(Rml::DataModelConstructor& c, const std::string& key, int& value,
                                              std::vector<Choice>& choices)
{
    auto& dropdown = m_dropdowns[key];
    dropdown.value = &value;
    dropdown.choices = &choices;
    BindValue(c, "adv_display_" + key, &dropdown.display);
    BindValue(c, "adv_choices_" + key, &choices);
}

void HelperAdvancedControls::SyncDropdownLabels()
{
    for (auto& [key, dropdown] : m_dropdowns)
    {
        const auto found = std::find_if(dropdown.choices->begin(), dropdown.choices->end(),
                                        [&dropdown](const Choice& choice) { return choice.id == *dropdown.value; });
        dropdown.display = found == dropdown.choices->end() ? "-" : found->text;
    }
}

void HelperAdvancedControls::Choose(const std::string& key, int value)
{
    const auto found = m_dropdowns.find(key);
    if (found == m_dropdowns.end())
        return;
    auto& dropdown = found->second;
    if (std::none_of(dropdown.choices->begin(), dropdown.choices->end(),
                     [value](const Choice& choice) { return choice.id == value; }))
        return;
    if (key == "adv_type" && value == -3 && m_rule.types.empty())
        return;
    *dropdown.value = value;
    if (key == "adv_type" && value != -3)
    {
        m_rule.types.clear();
        m_rule.label.clear();
        m_rule.group = -1;
        m_rule.slot = -1;
    }
    m_openDropdown.clear();
    Dirty();
}

void HelperAdvancedControls::BindDropdowns(Rml::DataModelConstructor& c)
{
    m_dropdowns.clear();
    m_staticChoices.clear();
    m_openDropdown.clear();
    BindValue(c, "adv_page", &m_page);
    BindValue(c, "adv_open_dropdown", &m_openDropdown);
    RegisterNumericDropdowns(c);
    for (const auto& field :
         {std::pair{"adv_luck", &m_rule.luck}, {"adv_excellent", &m_rule.excellent}, {"adv_ancient", &m_rule.ancient}})
    {
        auto& choices = m_staticChoices[field.first];
        choices = {{-1, m_labels["any"]}, {1, m_labels["yes"]}, {0, m_labels["no"]}};
        RegisterDropdown(c, field.first, *field.second, choices);
    }
    RegisterDropdown(c, "adv_type", m_rule.type, m_items);
    SyncDropdownLabels();
}

void HelperAdvancedControls::RegisterNumericDropdowns(Rml::DataModelConstructor& c)
{
    auto& choices = m_staticChoices["adv_minimum"];
    constexpr int MaximumLevel = 15;
    for (int level = 0; level <= MaximumLevel; ++level)
        choices.push_back({level, "+" + std::to_string(level)});
    RegisterDropdown(c, "adv_minimum", m_rule.minimumLevel, choices);
}

void HelperAdvancedControls::BindLabels(Rml::DataModelConstructor& c)
{
    // Labels are bound once per model creation and participate in normal locale/theme rebuilding.
    const std::pair<const char*, const wchar_t*> labels[] = {
        {"title", I18N::Game::HelperAdvanced},
        {"profiles", I18N::Game::HelperProfiles},
        {"profiles_help", I18N::Game::HelperProfilesHelp},
        {"switch_to", I18N::Game::HelperSwitchTo},
        {"loot", I18N::Game::HelperLootRules},
        {"name", I18N::Game::HelperProfileName},
        {"switch", I18N::Game::HelperSaveAndSwitch},
        {"search", I18N::Game::HelperSearchItems},
        {"minimum", I18N::Game::HelperMinimumLevel},
        {"exact", I18N::Game::HelperExactLevel},
        {"luck", I18N::Game::HelperLuck},
        {"excellent", I18N::Game::HelperExcellent},
        {"ancient", I18N::Game::HelperAncient},
        {"exclude", I18N::Game::HelperExclude},
        {"priority", I18N::Game::HelperPriority},
        {"restrict", I18N::Game::HelperRulesOnly},
        {"help", I18N::Game::HelperRulesHelp},
        {"any", I18N::Game::HelperAny},
        {"yes", I18N::Game::HelperRequired},
        {"no", I18N::Game::HelperAbsent},
        {"slot", I18N::Game::HelperEquipmentSlot},
        {"add", I18N::Game::HelperAddRule},
        {"remove", I18N::Game::HelperRemoveRule},
        {"new", I18N::Game::HelperNewRule},
        {"update", I18N::Game::HelperUpdateRule},
        {"save", I18N::Game::HelperSaveProfile},
        {"back", I18N::Game::HelperBack},
        {"xp_rate", I18N::Game::HelperXpPerHour},
        {"master_rate", I18N::Game::HelperMasterXpPerHour},
        {"more", I18N::Game::HelperMoreOptions},
    };
    for (const auto& [key, value] : labels)
    {
        m_labels[key] = Core::Text::ToUtf8(value);
        BindValue(c, std::string("adv_label_") + key, &m_labels[key]);
    }
}
} // namespace UI::MuHelper
