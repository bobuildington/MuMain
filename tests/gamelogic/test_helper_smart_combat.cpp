#include "stdafx.h"
#include "doctest.h"

#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInfomation.h"
#include "GameLogic/Automation/AttackSkillRotation.h"
#include "GameLogic/Skills/SkillManager.h"
#include "MUHelper/MuHelperData.h"

#include <memory>

namespace
{
struct ResourcesFixture
{
    CHARACTER hero;
    CHARACTER_MACHINE machine{};
    std::unique_ptr<SKILL_ATTRIBUTE[]> attributes = std::make_unique<SKILL_ATTRIBUTE[]>(MAX_SKILLS);
    CHARACTER* previousHero = Hero;
    CHARACTER_MACHINE* previousMachine = CharacterMachine;
    CHARACTER_ATTRIBUTE* previousCharacter = CharacterAttribute;
    SKILL_ATTRIBUTE* previousAttributes = SkillAttribute;
    MUHelper::ConfigData config;
    GameLogic::Automation::AttackSkillRotation rotation;

    ResourcesFixture()
    {
        Hero = &hero;
        CharacterMachine = &machine;
        CharacterAttribute = &machine.Character;
        SkillAttribute = attributes.get();
        hero.Class = CLASS_KNIGHT;
        machine.Character.Strength = 500;
        machine.Character.Level = 100;
        machine.Character.Mana = machine.Character.ManaMax = 100;
        machine.Character.SkillMana = machine.Character.SkillManaMax = 100;
        machine.Character.SkillNumber = 3;
        config.aiSkill = {41, 42, 43};
        for (int index = 0; index < 3; ++index)
            machine.Character.Skill[index] = static_cast<ActionSkillType>(config.aiSkill[index]);
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }

    ~ResourcesFixture()
    {
        Hero = previousHero;
        CharacterMachine = previousMachine;
        CharacterAttribute = previousCharacter;
        SkillAttribute = previousAttributes;
        gSkillManager.InvalidateSkillAttributeRequirementsCache();
    }
};
} // namespace

TEST_CASE("Smart helper switches single and group orders while honoring reserves and real cooldowns [helper][combat]")
{
    ResourcesFixture fixture;
    fixture.config.advanced.smartCombat = true;
    fixture.config.advanced.singlePriority = {1, 0, 2};
    fixture.config.advanced.areaPriority = {2, 0, 1};
    CHECK(fixture.rotation.Select(fixture.config, 0, 1, 0) == 42);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    CHECK(fixture.rotation.Select(fixture.config, 1, 4, 0) == 43);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    SkillAttribute[43].Delay = 500;
    CharacterAttribute->SkillDelay[2] = 50;
    CHECK(fixture.rotation.Select(fixture.config, 2, 4, 0) == 41);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    CHECK(CharacterAttribute->SkillDelay[2] == 50); // Selection must not consume or restart cooldowns.
    CharacterAttribute->SkillDelay[2] = 0;
    fixture.config.advanced.manaReservePercent = 50;
    SkillAttribute[43].Mana = 60;
    SkillAttribute[41].Mana = 50;
    CHECK(fixture.rotation.Select(fixture.config, 3, 4, 0) == 41);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    SkillAttribute[43].Mana = 0;
    SkillAttribute[43].AbilityGuage = 90;
    CharacterAttribute->SkillMana = 20;
    CHECK(fixture.rotation.Select(fixture.config, 4, 4, 0) == 41);
}

TEST_CASE("A refused priority skill yields for one helper second instead of claiming every turn [helper][combat]")
{
    ResourcesFixture fixture;
    fixture.config.advanced.smartCombat = true;
    CHECK(fixture.rotation.Select(fixture.config, 1, 4, 0) == 43);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Refused);
    CHECK(fixture.rotation.Select(fixture.config, 1, 4, 0) != 43);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    CHECK(fixture.rotation.Select(fixture.config, 2, 4, 0) == 43);
}

TEST_CASE("Legacy helper rotation remains the default when advanced priority is disabled [helper][combat]")
{
    ResourcesFixture fixture;
    CHECK_FALSE(fixture.config.advanced.smartCombat);
    CHECK(fixture.rotation.Select(fixture.config, 0, 1, 0) == 41);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);
    CHECK(fixture.rotation.Select(fixture.config, 1, 1, 0) == 42);
}

TEST_CASE("Smart helper includes an active Infinity Arrow surcharge in resource admission [helper][combat]")
{
    ResourcesFixture fixture;
    fixture.config.advanced.smartCombat = true;
    CharacterAttribute->Mana = 50;
    SkillAttribute[41].Mana = 40;
    SkillAttribute[42].Mana = SkillAttribute[43].Mana = 60;
    CHECK(fixture.rotation.Select(fixture.config, 0, 1, 0) == 41);
    fixture.rotation.Complete(GameLogic::Automation::SkillResult::Cast);

    CharacterMachine->InfinityArrowAdditionalMana = 20;
    Hero->Object.m_BuffMap.RegisterBuff(eBuff_InfinityArrow);
    CHECK(fixture.rotation.Select(fixture.config, 1, 1, 0) == AT_SKILL_UNDEFINED);
    CharacterAttribute->Mana = 60;
    CHECK(fixture.rotation.Select(fixture.config, 2, 1, 0) == 41);
}
