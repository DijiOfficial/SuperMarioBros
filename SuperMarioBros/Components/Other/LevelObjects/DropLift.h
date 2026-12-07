#pragma once
#include "Engine/Components/Component.h"
#include "PlatformRiders.h"

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class DropLift final : public diji::Component
    {
    public:
        explicit DropLift(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~DropLift() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        diji::Collider* m_ColliderCompPtr = nullptr;
        PlatformRiders m_Riders;
        float m_Speed = 0.0f;
    };
}
