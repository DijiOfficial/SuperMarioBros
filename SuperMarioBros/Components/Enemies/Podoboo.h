#pragma once
#include "BaseEnemy.h"

namespace superMarioBros
{
    class Podoboo final : public BaseEnemy
    {
    public:
        explicit Podoboo(diji::GameObject* ownerPtr) : BaseEnemy{ ownerPtr } {}
        ~Podoboo() noexcept override = default;

        void Init() override;
        void Update() override;
        void FixedUpdate() override;

        void HandleStomp(const diji::Collider*, const std::string&) override {}
        void HandleBumpedBehavior(bool, const bool = true) override {}
        void Kill(bool, const bool = true) override {}

    private:
        const PodobooData& m_PodobooData = GameData::GetInstance().GetPodobooData();
        float m_VerticalSpeed = 0.0f;
        float m_JumpTimer = m_PodobooData.firstJumpDelay;
        bool m_IsWaitingForFirstJump = true;

        void Launch();
        void MoveBelowScreen() const;
        [[nodiscard]] sf::Vector2f GetBelowScreenPosition() const;
        [[nodiscard]] float PickJumpInterval() const;
        [[nodiscard]] float GetScreenBottom() const;
        [[nodiscard]] bool IsPastLeftEdge() const;
    };
}
