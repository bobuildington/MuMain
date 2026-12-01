#pragma once

namespace Render::Renderer
{
// One optional GPU build attempt per pipeline generation, on the render thread.
class OptionalPipelineBuild
{
public:
    template <typename Builder> bool Ensure(bool requested, Builder&& builder)
    {
        if (!requested)
            return true;
        if (m_state == State::Idle)
        {
            m_state = State::Building;
            m_state = builder() ? State::Ready : State::Failed;
        }
        return m_state == State::Ready;
    }

    void Reset()
    {
        m_state = State::Idle;
    }

private:
    enum class State
    {
        Idle,
        Building,
        Ready,
        Failed
    };
    State m_state = State::Idle;
};
} // namespace Render::Renderer
