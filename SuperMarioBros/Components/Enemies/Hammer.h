#pragma once
#include "Engine/Components/Component.h"
#include "Engine/Interfaces/EventSystem.h"
#include "../../Singletons/GameData.h"

namespace diji
{
    class Collider;
    class SpriteRenderComponent;
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;

    class Hammer final : public diji::Component
    {
    public:
        explicit Hammer(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~Hammer() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override;

        void SetHeldPosition(const sf::Vector2f& position) const;
        void Throw(bool isThrowingRight);

        diji::Event<> OnDestroyedEvent;

    private:
        const HammerBroData& m_HammerBroData = GameData::GetInstance().GetHammerBroData();
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderCompPtr = nullptr;
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        sf::Vector2f m_Velocity{};
        bool m_IsThrown = false;
        bool m_HasHitPlayer = false;

        void CheckPlayerHit();
        [[nodiscard]] bool IsOffScreen() const;
    };
}
