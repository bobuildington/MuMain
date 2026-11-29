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
#include <sstream>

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

constexpr std::array<std::array<int, 3>, 6> Orders{{{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}};

int OrderIndex(const std::array<int, 3>& order)
{
    const auto found = std::find(Orders.begin(), Orders.end(), order);
    return found == Orders.end() ? 0 : static_cast<int>(found - Orders.begin());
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
    m_singleOrder = OrderIndex(m_settings.singlePriority);
    m_areaOrder = OrderIndex(m_settings.areaPriority);
    m_profileName = m_profiles.Document().profiles[m_profiles.Document().selected].name;
    m_targetProfile = m_profiles.Document().selected;
    m_profileChoices.clear();
    for (std::size_t i = 0; i < m_profiles.Document().profiles.size(); ++i)
        m_profileChoices.push_back({static_cast<int>(i), m_profiles.Document().profiles[i].name});
    SyncRules();
    Dirty();
}

MUHelper::ConfigData HelperAdvancedControls::Load(const MUHelper::ConfigData& legacy)
{
    if (!Hero || !CharacterAttribute)
        return legacy;
    const auto& configuration = GameConfig::GetInstance();
    const auto oldOwner = m_profiles.Document().owner;
    const bool loaded = m_profiles.Open(Core::Text::ToUtf8(configuration.GetServerIP().c_str()) + ":" +
                                            std::to_string(configuration.GetServerPort()),
                                        Core::Text::ToUtf8(LogInID), Core::Text::ToUtf8(Hero->ID), legacy);
    if (oldOwner != m_profiles.Document().owner)
    {
        auto& stats = MUHelper::g_MuHelper.Statistics();
        stats.Pause(std::chrono::steady_clock::now());
        stats.Reset(std::chrono::steady_clock::now());
    }
    auto config = loaded ? m_profiles.Current() : legacy;
    Stage(config);
    if (!loaded)
        Fail();
    return config;
}

bool HelperAdvancedControls::Save(MUHelper::ConfigData& config)
{
    if (m_singleOrder < 0 || m_singleOrder >= static_cast<int>(Orders.size()) || m_areaOrder < 0 ||
        m_areaOrder >= static_cast<int>(Orders.size()))
    {
        Fail();
        return false;
    }
    m_settings.singlePriority = Orders[m_singleOrder];
    m_settings.areaPriority = Orders[m_areaOrder];
    config.advanced = m_settings;
    if (!m_profiles.Save(config, m_profileName))
    {
        Fail();
        return false;
    }
    m_status = Core::Text::ToUtf8(I18N::Game::HelperSaved);
    Dirty();
    return true;
}

void HelperAdvancedControls::Switch(int index)
{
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
    m_items.clear();
    m_items.push_back({-1, Core::Text::ToUtf8(I18N::Game::HelperAnyItem)});
    const auto search = Fold(m_search);
    constexpr std::size_t MaximumSearchMatches = 200;
    for (const auto& item : g_ItemDatabase.GetAllSlots())
    {
        if (!item.Exists())
            continue;
        const auto name = Core::Text::ToUtf8(item.name.c_str());
        if (!search.empty() && Fold(name).find(search) == std::string::npos)
            continue;
        if (m_items.size() > MaximumSearchMatches)
            break;
        const int type = item.group * MAX_ITEM_INDEX + item.number;
        m_items.push_back({type, name + " [" + std::to_string(item.group) + "," + std::to_string(item.number) + "]"});
    }
    if (m_rule.type >= 0 &&
        std::none_of(m_items.begin(), m_items.end(), [this](const Choice& item) { return item.id == m_rule.type; }))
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
            item ? Core::Text::ToUtf8(item->name.c_str())
                 : (rule.group >= 0 ? std::string("[") + std::to_string(rule.group) + ",*]" : "*");
        const auto verb = rule.exclude ? I18N::Game::HelperExclude : I18N::Game::HelperInclude;
        std::string summary = Core::Text::ToUtf8(verb) + " " + identity + " / +" +
                              std::to_string(rule.exactLevel >= 0 ? rule.exactLevel : rule.minimumLevel) +
                              (rule.exactLevel >= 0 ? " =" : " >=") + " / " +
                              Core::Text::ToUtf8(I18N::Game::HelperPriority) + " " + std::to_string(rule.priority);
        const auto option = [&summary](const wchar_t* label, int requirement)
        {
            if (requirement >= 0)
                summary += " / " + Core::Text::ToUtf8(label) + ": " +
                           Core::Text::ToUtf8(requirement ? I18N::Game::HelperRequired : I18N::Game::HelperAbsent);
        };
        option(I18N::Game::HelperLuck, rule.luck);
        option(I18N::Game::HelperExcellent, rule.excellent);
        option(I18N::Game::HelperAncient, rule.ancient);
        if (rule.slot >= 0 && rule.slot + 1 < static_cast<int>(m_slots.size()))
            summary += " / " + m_slots[rule.slot + 1].text;
        m_rules.push_back({static_cast<int>(index), std::move(summary)});
    }
    Dirty();
}

void HelperAdvancedControls::AddRule()
{
    auto rule = m_rule;
    if (m_family && rule.type >= 0)
    {
        rule.group = rule.type / MAX_ITEM_INDEX;
        rule.type = -1;
    }
    if (!MUHelper::ValidRule(rule) || m_settings.lootRules.size() >= 64 ||
        (rule.type >= 0 && !g_ItemDatabase.Find(rule.type)))
    {
        Fail();
        return;
    }
    m_settings.lootRules.push_back(rule);
    SyncRules();
}

void HelperAdvancedControls::Update()
{
    if (m_search != m_previousSearch || m_items.empty())
        SearchItems();
    const auto now = std::chrono::steady_clock::now();
    if (now < m_nextStatistics)
        return;
    m_nextStatistics = now + std::chrono::seconds(1);
    const auto& stats = MUHelper::g_MuHelper.Statistics();
    const double seconds = stats.Seconds(now);
    std::ostringstream text;
    text << static_cast<std::uint64_t>(seconds) << " s / XP " << stats.Experience() << " / ML XP "
         << stats.MasterExperience() << "\n"
         << (seconds > 0 ? stats.Experience() * 3600.0 / seconds : 0) << " XP/h\n"
         << stats.Kills() << " / " << stats.Deaths() << "\n"
         << stats.Pickups()[0] << " / " << stats.Pickups()[1] << " / " << stats.Pickups()[2] << "\n"
         << stats.PotionRequests() << " / " << stats.Recoveries();
    m_statistics = text.str();
    if (m_markDirty)
        m_markDirty("adv_statistics");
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
    BindCombatFields(c);
    BindEvents(c);
    BindLabels(c);
    BindDropdowns(c);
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
    BindValue(c, "adv_profiles", &m_profileChoices);
    m_slots.clear();
    m_slots.push_back({-1, Core::Text::ToUtf8(I18N::Game::HelperAny)});
    const wchar_t* slotNames[] = {I18N::Game::HelperMainHand, I18N::Game::HelperOffHand, I18N::Game::HelperHelm,
                                  I18N::Game::HelperArmor,    I18N::Game::HelperPants,   I18N::Game::HelperGloves,
                                  I18N::Game::HelperBoots,    I18N::Game::HelperWings,   I18N::Game::HelperPet,
                                  I18N::Game::HelperPendant,  I18N::Game::HelperRing};
    for (std::size_t i = 0; i < std::size(slotNames); ++i)
        m_slots.push_back({static_cast<int>(i), Core::Text::ToUtf8(slotNames[i])});
    BindValue(c, "adv_slots", &m_slots);
    BindValue(c, "adv_target_profile", &m_targetProfile);
    BindValue(c, "adv_status", &m_status);
    BindValue(c, "adv_search", &m_search);
    BindValue(c, "adv_items", &m_items);
    BindValue(c, "adv_rules", &m_rules);
}

void HelperAdvancedControls::BindLootFields(Rml::DataModelConstructor& c)
{
    BindValue(c, "adv_rule_index", &m_ruleIndex);
    BindValue(c, "adv_type", &m_rule.type);
    BindValue(c, "adv_minimum", &m_rule.minimumLevel);
    BindValue(c, "adv_exact", &m_rule.exactLevel);
    BindValue(c, "adv_luck", &m_rule.luck);
    BindValue(c, "adv_excellent", &m_rule.excellent);
    BindValue(c, "adv_ancient", &m_rule.ancient);
    BindValue(c, "adv_slot", &m_rule.slot);
    BindValue(c, "adv_priority", &m_rule.priority);
    BindValue(c, "adv_exclude", &m_rule.exclude);
    BindValue(c, "adv_family", &m_family);
    BindValue(c, "adv_restrict", &m_settings.restrictToRules);
    BindValue(c, "adv_reserve", &m_settings.reserveCells);
    BindValue(c, "adv_scarce", &m_settings.scarcePriority);
}

void HelperAdvancedControls::BindCombatFields(Rml::DataModelConstructor& c)
{
    BindValue(c, "adv_smart", &m_settings.smartCombat);
    m_orders.clear();
    for (std::size_t i = 0; i < Orders.size(); ++i)
        m_orders.push_back({static_cast<int>(i), std::to_string(Orders[i][0] + 1) + " > " +
                                                     std::to_string(Orders[i][1] + 1) + " > " +
                                                     std::to_string(Orders[i][2] + 1)});
    BindValue(c, "adv_orders", &m_orders);
    BindValue(c, "adv_single", &m_singleOrder);
    BindValue(c, "adv_area", &m_areaOrder);
    BindValue(c, "adv_area_count", &m_settings.areaMonsterCount);
    BindValue(c, "adv_mana_reserve", &m_settings.manaReservePercent);
    BindValue(c, "adv_ag_reserve", &m_settings.agReservePercent);
    BindValue(c, "adv_mana_potion", &m_settings.manaPotion);
    BindValue(c, "adv_mana_threshold", &m_settings.manaPotionPercent);
    BindValue(c, "adv_stop", &m_settings.emergencyStopPercent);
    BindValue(c, "adv_statistics", &m_statistics);
}

void HelperAdvancedControls::BindEvents(Rml::DataModelConstructor& c)
{
    BindDropdownEvents(c);
    c.BindEventCallback("advanced_switch",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() == 1)
                                Switch(args[0].Get<int>(-1));
                        });
    c.BindEventCallback("advanced_add",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&) { AddRule(); });
    c.BindEventCallback("advanced_remove",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        {
                            if (m_ruleIndex >= 0 && m_ruleIndex < static_cast<int>(m_settings.lootRules.size()))
                                m_settings.lootRules.erase(m_settings.lootRules.begin() + m_ruleIndex);
                            m_ruleIndex = -1;
                            SyncRules();
                        });
    c.BindEventCallback("advanced_toggle",
                        [this](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList& args)
                        {
                            if (args.size() != 1)
                                return;
                            const auto key = args[0].Get<Rml::String>();
                            if (key == "family")
                                m_family = !m_family;
                            else if (key == "exclude")
                                m_rule.exclude = !m_rule.exclude;
                            else if (key == "restrict")
                                m_settings.restrictToRules = !m_settings.restrictToRules;
                            else if (key == "smart")
                                m_settings.smartCombat = !m_settings.smartCombat;
                            else if (key == "mana")
                                m_settings.manaPotion = !m_settings.manaPotion;
                            Dirty();
                        });
    c.BindEventCallback("advanced_reset_stats", [](Rml::DataModelHandle, Rml::Event&, const Rml::VariantList&)
                        { MUHelper::g_MuHelper.Statistics().Reset(std::chrono::steady_clock::now()); });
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
    *dropdown.value = value;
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
    m_staticChoices["adv_page"] = {
        {0, m_labels["profiles"]}, {1, m_labels["loot"]}, {2, m_labels["combat"]}, {3, m_labels["stats"]}};
    RegisterDropdown(c, "adv_page", m_page, m_staticChoices["adv_page"]);
    RegisterNumericDropdowns(c);
    for (const auto& field :
         {std::pair{"adv_luck", &m_rule.luck}, {"adv_excellent", &m_rule.excellent}, {"adv_ancient", &m_rule.ancient}})
    {
        auto& choices = m_staticChoices[field.first];
        choices = {{-1, m_labels["any"]}, {1, m_labels["yes"]}, {0, m_labels["no"]}};
        RegisterDropdown(c, field.first, *field.second, choices);
    }
    RegisterDropdown(c, "adv_target_profile", m_targetProfile, m_profileChoices);
    RegisterDropdown(c, "adv_type", m_rule.type, m_items);
    RegisterDropdown(c, "adv_slot", m_rule.slot, m_slots);
    RegisterDropdown(c, "adv_rule_index", m_ruleIndex, m_rules);
    RegisterDropdown(c, "adv_single", m_singleOrder, m_orders);
    RegisterDropdown(c, "adv_area", m_areaOrder, m_orders);
    SyncDropdownLabels();
}

void HelperAdvancedControls::RegisterNumericDropdowns(Rml::DataModelConstructor& c)
{
    struct NumericField
    {
        const char* key;
        int* value;
        int first;
        int last;
    };
    const NumericField fields[] = {{"adv_minimum", &m_rule.minimumLevel, 0, 15},
                                   {"adv_exact", &m_rule.exactLevel, -1, 15},
                                   {"adv_priority", &m_rule.priority, 0, 9},
                                   {"adv_scarce", &m_settings.scarcePriority, 0, 9},
                                   {"adv_reserve", &m_settings.reserveCells, 0, 240},
                                   {"adv_area_count", &m_settings.areaMonsterCount, 2, 20},
                                   {"adv_mana_reserve", &m_settings.manaReservePercent, 0, 100},
                                   {"adv_ag_reserve", &m_settings.agReservePercent, 0, 100},
                                   {"adv_mana_threshold", &m_settings.manaPotionPercent, 0, 100},
                                   {"adv_stop", &m_settings.emergencyStopPercent, 0, 50}};
    for (const auto& field : fields)
    {
        auto& choices = m_staticChoices[field.key];
        for (int value = field.first; value <= field.last; ++value)
            choices.push_back({value, value == -1 ? "*" : std::to_string(value)});
        RegisterDropdown(c, field.key, *field.value, choices);
    }
}

void HelperAdvancedControls::BindLabels(Rml::DataModelConstructor& c)
{
    // Labels are bound once per model creation and participate in normal locale/theme rebuilding.
    const std::pair<const char*, const wchar_t*> labels[] = {{"title", I18N::Game::HelperAdvanced},
                                                             {"profiles", I18N::Game::HelperProfiles},
                                                             {"profiles_help", I18N::Game::HelperProfilesHelp},
                                                             {"switch_to", I18N::Game::HelperSwitchTo},
                                                             {"loot", I18N::Game::HelperLootRules},
                                                             {"combat", I18N::Game::HelperCombatSafety},
                                                             {"stats", I18N::Game::HelperSessionStatistics},
                                                             {"name", I18N::Game::HelperProfileName},
                                                             {"switch", I18N::Game::HelperSaveAndSwitch},
                                                             {"search", I18N::Game::HelperSearchItems},
                                                             {"family", I18N::Game::HelperWholeFamily},
                                                             {"minimum", I18N::Game::HelperMinimumLevel},
                                                             {"exact", I18N::Game::HelperExactLevel},
                                                             {"luck", I18N::Game::HelperLuck},
                                                             {"excellent", I18N::Game::HelperExcellent},
                                                             {"ancient", I18N::Game::HelperAncient},
                                                             {"exclude", I18N::Game::HelperExclude},
                                                             {"priority", I18N::Game::HelperPriority},
                                                             {"restrict", I18N::Game::HelperRulesOnly},
                                                             {"reserve", I18N::Game::HelperReserveCells},
                                                             {"scarce", I18N::Game::HelperScarcePriority},
                                                             {"smart", I18N::Game::HelperPriorityCombat},
                                                             {"single", I18N::Game::HelperSingleFirst},
                                                             {"area", I18N::Game::HelperAreaFirst},
                                                             {"count", I18N::Game::HelperAreaCount},
                                                             {"mana", I18N::Game::HelperManaReserve},
                                                             {"ag", I18N::Game::HelperAGReserve},
                                                             {"potion", I18N::Game::HelperManaPotion},
                                                             {"threshold", I18N::Game::HelperManaThreshold},
                                                             {"stop", I18N::Game::HelperEmergencyStop},
                                                             {"stats_help", I18N::Game::HelperStatisticsHelp},
                                                             {"help", I18N::Game::HelperRulesHelp},
                                                             {"any", I18N::Game::HelperAny},
                                                             {"yes", I18N::Game::HelperRequired},
                                                             {"no", I18N::Game::HelperAbsent},
                                                             {"slot", I18N::Game::HelperEquipmentSlot},
                                                             {"add", I18N::Game::HelperAddRule},
                                                             {"remove", I18N::Game::HelperRemoveRule},
                                                             {"reset", I18N::Game::HelperResetStatistics}};
    for (const auto& [key, value] : labels)
    {
        m_labels[key] = Core::Text::ToUtf8(value);
        BindValue(c, std::string("adv_label_") + key, &m_labels[key]);
    }
}
} // namespace UI::MuHelper
