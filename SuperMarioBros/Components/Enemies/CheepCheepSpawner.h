#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"
#include "../../Singletons/GameManager.h"

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class PlayerCharacter;

    class CheepCheepSpawner final : public diji::Component
    {
    public:
        explicit CheepCheepSpawner(diji::GameObject* ownerPtr, bool isStopMarker, EnemyFrenzy frenzy);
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
        const FlyingCheepCheepData& m_FlyingCheepCheepData = GameData::GetInstance().GetFlyingCheepCheepData();
        const BulletBillData& m_BulletBillData = GameData::GetInstance().GetBulletBillData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        int m_SpawnedCount = 0;
        float m_SpawnTimer = 0.0f;
        int m_UsedHeightsMask = 0;
        int m_ActivationMilestone = -1;
        EnemyFrenzy m_Frenzy = EnemyFrenzy::SwimmingCheepCheep;
        bool m_IsStopMarker = false;
        bool m_IsSpawning = false;
        bool m_IsWaitingForPlayer = false;

        void CheckActivation(int milestone);
        void Activate();
        [[nodiscard]] bool HasPlayerReachedMarker() const;
        void UpdateSwimmingSpawns(float deltaTime);
        void UpdateFlyingSpawns(float deltaTime);
        void UpdateBulletBillSpawns(float deltaTime);
        void SpawnCheepCheep();
        void SpawnFlyingCheepCheep();
        void SpawnBulletBill();
        void OnSpawnedEnemyDestroyed();
        [[nodiscard]] float PickFlyingSpeed(float spawnX, float playerX) const;
        [[nodiscard]] float PickSpawnHeight(const std::vector<float>& heights);
        [[nodiscard]] float PickSpawnInterval() const;
    };
}
