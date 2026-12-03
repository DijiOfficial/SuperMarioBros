#pragma once
#include "Engine/Components/Component.h"
#include "../../../Singletons/GameData.h"

namespace diji
{
    class Collider;
    class SpriteRenderComponent;
}

namespace superMarioBros
{
    class ISpringBouncable;

    class Springboard final : public diji::Component
    {
    public:
        explicit Springboard(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~Springboard() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void TryStartBounce(const diji::GameObject* rider);

    private:
        const SpringboardData& m_SpringboardData = GameData::GetInstance().GetSpringboardData();
        diji::Collider* m_ColliderCompPtr = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderCompPtr = nullptr;
        ISpringBouncable* m_RiderPtr = nullptr;
        size_t m_StepIndex = 0;
        float m_StepTimer = 0.0f;

        void ApplyStep() const;
        void Launch();
        [[nodiscard]] static float GetLaunchSpeed(float height);
    };
}
