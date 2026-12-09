#pragma once
#include "Engine/Components/Component.h"
#include "../../../Singletons/GameData.h"

#include <vector>

namespace diji
{
    class Camera;
    class Collider;
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;

    class FireBar final : public diji::Component
    {
    public:
        explicit FireBar(diji::GameObject* ownerPtr, bool isClockwise, bool isFast);
        ~FireBar() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void AddSegment(diji::Transform* segmentTransformCompPtr);

    private:
        const FireBarData& m_FireBarData = GameData::GetInstance().GetFireBarData();
        diji::Transform* m_TransformCompPtr = nullptr;
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Camera* m_CameraCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        std::vector<diji::Transform*> m_SegmentTransformCompPtrs;
        float m_AngularSpeed = 0.0f;
        float m_Angle = 0.0f;
        bool m_IsActivated = false;

        void UpdateSegmentPositions() const;
        void CheckPlayerHit() const;
        [[nodiscard]] bool IsNearScreen() const;
    };
}
