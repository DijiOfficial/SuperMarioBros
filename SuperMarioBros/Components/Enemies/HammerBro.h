#pragma once
#include "BaseEnemy.h"

#include <optional>

namespace superMarioBros
{
    class Hammer;

    class HammerBro final : public BaseEnemy
    {
    public:
        explicit HammerBro(diji::GameObject* ownerPtr) : BaseEnemy{ ownerPtr } {}
        ~HammerBro() noexcept override = default;

        void Start() override;
        void Update() override;
        void FixedUpdate() override;

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleStomp(const diji::Collider* other, const std::string& score) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        [[nodiscard]] int GetStompPoints() const override { return m_HammerBroData.stompPoints; }

    private:
        const HammerBroData& m_HammerBroData = GameData::GetInstance().GetHammerBroData();
        diji::Transform* m_PlayerTransformCompPtr = nullptr;
        Hammer* m_HeldHammerPtr = nullptr;
        float m_VerticalSpeed = 0.0f;
        float m_ShimmyDirection = -1.0f;
        float m_ShimmyTimer = m_HammerBroData.shimmyTime;
        float m_ChaseTimer = m_HammerBroData.chaseDelay;
        float m_ThrowTimer = m_HammerBroData.throwInterval;
        float m_HoldTimer = 0.0f;
        float m_JumpTimer = 0.0f;
        float m_IgnoreLandingTimer = 0.0f;
        bool m_IsGrounded = true;
        bool m_IsFacingRight = false;

        void UpdateFacing(bool forceUpdate = false);
        void UpdateHorizontalSpeed(float deltaTime);
        void UpdateVerticalMovement(float deltaTime, sf::Vector2f& position);
        void UpdateThrowing(float deltaTime);
        void Jump();
        void StartHolding();
        void ReleaseHammer();
        void DropHeldHammer();
        void SetThrowPose(bool isThrowing) const;
        void Kill(float verticalSpeed);
        [[nodiscard]] std::optional<float> FindLandingTop(float previousFeetY, float feetY) const;
        [[nodiscard]] float GetFeetY() const;
        [[nodiscard]] float PickJumpInterval() const;
        [[nodiscard]] bool IsOnScreen() const;
    };
}
