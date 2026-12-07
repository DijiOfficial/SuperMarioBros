#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

#include <memory>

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
        explicit BulletBillCannon(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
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
        inline static std::shared_ptr<int> s_BulletCount = std::make_shared<int>(0);
        const BulletBillData& m_BulletBillData = GameData::GetInstance().GetBulletBillData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        float m_FrameTimer = 0.0f;
        int m_FireTimer = 0;

        void RunCannonFrame();
        void Fire() const;
        [[nodiscard]] bool IsOnScreen() const;
    };
}
