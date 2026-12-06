#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

#include <memory>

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
        std::shared_ptr<int> m_BubbleCount = std::make_shared<int>(0);
        float m_SpawnTimer = 0.0f;

        void SpawnBubble() const;
    };
}
