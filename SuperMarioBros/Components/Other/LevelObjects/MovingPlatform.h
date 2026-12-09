#pragma once
#include "Engine/Components/Component.h"
#include "PlatformRiders.h"

#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Camera;
    class Collider;
    enum class Directions;
}

namespace superMarioBros
{
    class MovingPlatform final : public diji::Component
    {
    public:
        explicit MovingPlatform(diji::GameObject* ownerPtr, diji::Directions direction, int range, bool waitsForRider);
        ~MovingPlatform() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;
        
        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override;

        void SetRope(const diji::GameObject* rope) { m_RopePtr = rope; }

    private:
        diji::Collider* m_ColliderCompPtr = nullptr;
        const diji::Camera* m_CameraCompPtr = nullptr;
        const diji::GameObject* m_RopePtr = nullptr;
        sf::Vector2f m_MoveDirection{};
        PlatformRiders m_Riders;
        float m_Phase = 0.0f;
        int m_Range = 0;
        bool m_WaitsForRider = false;
        bool m_IsWaitingForRider = false;
        bool m_IsActivated = false;

        [[nodiscard]] sf::Vector2f ComputeMoveDelta();
        [[nodiscard]] bool TryWrapAroundLevel(sf::Vector2f& position) const;
        [[nodiscard]] bool IsNearScreen() const;
    };
}
