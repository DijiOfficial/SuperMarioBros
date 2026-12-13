#pragma once
#include "Command.h"

namespace diji
{
    class GameObject;

    class GameActorCommands : public Command
    {
    public:
        explicit GameActorCommands(GameObject* actor) : m_ActorPtr{ actor } {}
        ~GameActorCommands() noexcept override = default;

        [[nodiscard]] bool IsBoundTo(const GameObject* actor) const { return m_ActorPtr == actor; }

    protected:
        [[nodiscard]] GameObject* GetGameActor() const { return m_ActorPtr; }

    private:
        GameObject* m_ActorPtr;
    };
}