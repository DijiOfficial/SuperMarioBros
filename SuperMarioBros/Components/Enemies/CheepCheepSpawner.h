#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

#include <memory>

namespace superMarioBros
{
    class PlayerCharacter;

    class CheepCheepSpawner final : public diji::Component
    {
    public:
        explicit CheepCheepSpawner(diji::GameObject* ownerPtr, const bool isStopMarker) : Component{ ownerPtr }, m_IsStopMarker{ isStopMarker } {}
        ~CheepCheepSpawner() noexcept override = default;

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
        const CheepCheepData& m_CheepCheepData = GameData::GetInstance().GetCheepCheepData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        std::shared_ptr<int> m_SpawnedCount = std::make_shared<int>(0);
        float m_SpawnTimer = 0.0f;
        int m_UsedHeightsMask = 0;
        int m_ActivationMilestone = -1;
        bool m_IsStopMarker = false;
        bool m_IsSpawning = false;

        void CheckActivation(int milestone);
        void SpawnCheepCheep();
        [[nodiscard]] float PickSpawnHeight();
        [[nodiscard]] float PickSpawnInterval() const;
    };
}
