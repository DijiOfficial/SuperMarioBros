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

    class BulletBillCannon final : public diji::Component
    {
    public:
        explicit BulletBillCannon(diji::GameObject* ownerPtr, const bool isHardMode) : Component{ ownerPtr }, m_IsHardMode{ isHardMode } {}
        ~BulletBillCannon() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        const BulletBillData& m_BulletBillData = GameData::GetInstance().GetBulletBillData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        float m_FrameTimer = 0.0f;
        int m_FireTimer = 0;
        bool m_IsHardMode = false;

        void RunCannonFrame();
        void Fire();
        [[nodiscard]] bool IsOnScreen() const;
    };
}
