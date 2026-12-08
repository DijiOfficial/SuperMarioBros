#pragma once
#include "Engine/Components/Component.h"

namespace diji
{
    class Transform;
}

namespace superMarioBros
{
    class BroadcastPlayerPosition final : public diji::Component
    {
    public:
        explicit BroadcastPlayerPosition(diji::GameObject* ownerPtr) : Component(ownerPtr) {}
        ~BroadcastPlayerPosition() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}
        
        void Update() override {}
        void FixedUpdate() override {} 
        void LateUpdate() override;

        void OnDisable() override {}
        void OnDestroy() override {}

        void ResetMilestones(const int originMilestone = 0) { m_LastBroadcastedMileStone = originMilestone; m_IsFirstUpdate = true; }
        void RestoreMilestone(const int milestone) { m_LastBroadcastedMileStone = milestone; m_IsFirstUpdate = false; }
        [[nodiscard]] int GetLastMilestone() const { return m_LastBroadcastedMileStone; }

        diji::Event<int> OnPositionMileStoneReachedEvent;

    private:
        diji::Transform* m_TransformCompPtr = nullptr;

        int m_LastBroadcastedMileStone = 0;
        bool m_IsFirstUpdate = true;
    };
}
