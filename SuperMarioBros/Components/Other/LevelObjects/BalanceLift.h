#pragma once
#include "Engine/Components/Component.h"
#include "PlatformRiders.h"

namespace diji
{
    class Collider;
    class SpriteRenderComponent;
}

namespace superMarioBros
{
    class BalanceLift final : public diji::Component
    {
    public:
        explicit BalanceLift(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~BalanceLift() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override;

        void SetRope(const diji::GameObject* rope);
        void LinkPartner(BalanceLift* partner);

    private:
        diji::Collider* m_ColliderCompPtr = nullptr;
        const diji::GameObject* m_RopePtr = nullptr;
        diji::SpriteRenderComponent* m_RopeSpriteCompPtr = nullptr;
        BalanceLift* m_PartnerPtr = nullptr;
        PlatformRiders m_Riders;
        float m_Speed = 0.0f;
        bool m_IsLeader = false;
        bool m_IsFalling = false;

        void UpdateBalance(float deltaTime);
        void UpdateFall(float deltaTime);
        void BreakRope(const diji::Collider* player);
        void Move(float deltaY);
        void UpdateRope() const;
        [[nodiscard]] float GetTop() const;
    };
}
