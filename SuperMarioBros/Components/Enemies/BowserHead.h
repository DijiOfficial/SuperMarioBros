#pragma once
#include "Engine/Components/Component.h"

namespace superMarioBros
{
    class Bowser;

    class BowserHead final : public diji::Component
    {
    public:
        explicit BowserHead(diji::GameObject* ownerPtr, Bowser* bowserCompPtr) : Component{ ownerPtr }, m_BowserCompPtr{ bowserCompPtr } {}
        ~BowserHead() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&) override;

    private:
        Bowser* m_BowserCompPtr = nullptr;
    };
}
