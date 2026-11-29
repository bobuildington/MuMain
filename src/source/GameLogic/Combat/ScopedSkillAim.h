#pragma once

class CHARACTER;

namespace GameLogic::Combat
{
// Holds automation's validated aim for every stage of a synchronous cast.
class ScopedSkillAim
{
public:
    ScopedSkillAim(CHARACTER& caster, int skill, const float position[3], int selection);
    ~ScopedSkillAim();
    ScopedSkillAim(const ScopedSkillAim&) = delete;
    ScopedSkillAim& operator=(const ScopedSkillAim&) = delete;

    static bool ApplyTo(CHARACTER& caster, int skill);

private:
    static thread_local const ScopedSkillAim* s_activeAim;
    const ScopedSkillAim* m_previousAim;
    CHARACTER& m_caster;
    int m_skill;
    float m_position[3];
    int m_previousSelection;
};
} // namespace GameLogic::Combat
