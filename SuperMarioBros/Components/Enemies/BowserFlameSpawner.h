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

    class BowserFlameSpawner final : public diji::Component
    {
    public:
        explicit BowserFlameSpawner(diji::GameObject* ownerPtr, const bool isHardMode) : Component{ ownerPtr }, m_IsHardMode{ isHardMode } {}
        ~BowserFlameSpawner() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void SetActivationMilestone(const int milestone) { m_ActivationMilestone = milestone; }

    private:
        const BowserData& m_BowserData = GameData::GetInstance().GetBowserData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        float m_SpawnTimer = 0.0f;
        size_t m_DelayIndex = 0;
        int m_ActivationMilestone = -1;
        bool m_IsSpawning = false;
        bool m_IsWaitingForPlayer = false;
        bool m_IsHardMode = false;

        void CheckActivation(int milestone);
        void Activate();
        [[nodiscard]] bool HasPlayerReachedMarker() const;
        [[nodiscard]] static bool IsBowserActive();
        void SpawnFlame() const;
    };
}
