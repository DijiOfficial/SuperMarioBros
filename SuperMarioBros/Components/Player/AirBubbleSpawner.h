#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class PlayerCharacter;
    class PlayerInputManager;
    class PlayerSwimming;

    class AirBubbleSpawner final : public diji::Component
    {
    public:
        explicit AirBubbleSpawner(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~AirBubbleSpawner() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        const AirBubbleData& m_AirBubbleData = GameData::GetInstance().GetAirBubbleData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        PlayerInputManager* m_PlayerInputManagerCompPtr = nullptr;
        PlayerSwimming* m_PlayerSwimmingCompPtr = nullptr;
        diji::Collider* m_ColliderCompPtr = nullptr;
        float m_SpawnTimer = 0.0f;
        int m_BubbleCount = 0;

        void SpawnBubble();
        void OnAirBubbleDestroyed();
    };
}
