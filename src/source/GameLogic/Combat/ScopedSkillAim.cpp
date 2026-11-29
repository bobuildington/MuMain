#include "stdafx.h"
#include "GameLogic/Combat/ScopedSkillAim.h"

#include "Engine/Object/ZzzCharacter.h"

#include <algorithm>

extern int SelectedCharacter, TargetX, TargetY;

namespace GameLogic::Combat
{
thread_local const ScopedSkillAim* ScopedSkillAim::s_activeAim = nullptr;

ScopedSkillAim::ScopedSkillAim(CHARACTER& caster, int skill, const float position[3], int selection)
    : m_previousAim(s_activeAim), m_caster(caster), m_skill(skill), m_previousSelection(SelectedCharacter)
{
    std::copy_n(position, 3, m_position);
    SelectedCharacter = selection;
    s_activeAim = this;
}

ScopedSkillAim::~ScopedSkillAim()
{
    s_activeAim = m_previousAim;
    SelectedCharacter = m_previousSelection;
}

bool ScopedSkillAim::ApplyTo(CHARACTER& caster, int skill)
{
    if (s_activeAim == nullptr || &s_activeAim->m_caster != &caster || s_activeAim->m_skill != skill)
    {
        return false;
    }
    std::copy_n(s_activeAim->m_position, 3, caster.TargetPosition);
    TargetX = static_cast<int>(caster.TargetPosition[0] / TERRAIN_SCALE);
    TargetY = static_cast<int>(caster.TargetPosition[1] / TERRAIN_SCALE);
    return true;
}
} // namespace GameLogic::Combat
