#pragma once
#include "Engine/Components/Component.h"

#include <SFML/Graphics/Rect.hpp>

namespace diji
{
    class Collider;
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;
    class PlayerInputManager;
    class PlayerSwimming;

    class CheckPlayerTopPixel final : public diji::Component
    {
    public:
        explicit CheckPlayerTopPixel(diji::GameObject* ownerPtr) : Component(ownerPtr){}
        ~CheckPlayerTopPixel() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}
        
        void Update() override;
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        void HandleHeadHit(const diji::Collider* other);
        [[nodiscard]] const diji::Collider* FindBlockAboveHead(const sf::FloatRect& aabb) const;

        PlayerInputManager* m_PlayerInputManagerCompPtr = nullptr;
        PlayerSwimming* m_PlayerSwimmingCompPtr = nullptr;
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::Collider* m_ColliderCompPtr = nullptr;
        bool m_WasRising = false;
        bool m_WasJumping = false;
        int m_JumpStartChecksLeft = 0;
    };
}
