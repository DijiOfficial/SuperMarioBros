#pragma once
#include "SwimmingEnemy.h"

namespace superMarioBros
{
    class Blooper final : public SwimmingEnemy
    {
    public:
        explicit Blooper(diji::GameObject* ownerPtr, bool isHardMode);
        ~Blooper() noexcept override = default;

        void Start() override;

    protected:
        void Swim(float deltaTime) override;

    private:
        enum class BlooperState : std::uint8_t
        {
            Swimming,
            Floating
        };

        const BlooperData& m_BlooperData = GameData::GetInstance().GetBlooperData();
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        BlooperState m_State = BlooperState::Swimming;
        float m_StepTimer = 0.0f;
        float m_FloatTimer = 0.0f;
        float m_Direction = -1.0f;
        int m_SpeedStep = 0;
        bool m_IsAccelerating = true;
        bool m_IsHardMode = false;

        void UpdateSwimming(float deltaTime);
        void UpdateFloating(float deltaTime);
        void StartSwimming();
        void StartFloating();
        void TryTurnTowardsPlayer(float deltaTime);
        [[nodiscard]] bool IsHighAbovePlayer() const;
        void SetFrame(int frame) const;
    };
}
