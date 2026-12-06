#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

#include <memory>

namespace diji
{
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;

    class AirBubble final : public diji::Component
    {
    public:
        explicit AirBubble(diji::GameObject* ownerPtr, std::shared_ptr<int> bubbleCount);
        ~AirBubble() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override;

    private:
        const AirBubbleData& m_AirBubbleData = GameData::GetInstance().GetAirBubbleData();
        diji::Transform* m_TransformCompPtr = nullptr;
        const PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        std::shared_ptr<int> m_BubbleCount;
    };
}
