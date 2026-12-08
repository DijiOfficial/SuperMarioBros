#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

namespace diji
{
    class Collider;
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;

    class BowserFire final : public diji::Component
    {
    public:
        explicit BowserFire(diji::GameObject* ownerPtr, const float targetY, const float speed) : Component{ ownerPtr }, m_TargetY{ targetY }, m_Speed{ speed } {}
        ~BowserFire() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        const BowserData& m_BowserData = GameData::GetInstance().GetBowserData();
        diji::Transform* m_TransformCompPtr = nullptr;
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        float m_TargetY = 0.0f;
        float m_Speed = 0.0f;

        void CheckPlayerHit() const;
        [[nodiscard]] bool IsPastLeftEdge() const;
    };
}
