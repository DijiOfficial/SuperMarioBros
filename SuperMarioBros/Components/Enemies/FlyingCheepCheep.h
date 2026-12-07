#pragma once
#include "BaseEnemy.h"

#include <memory>

namespace superMarioBros
{
    class FlyingCheepCheep final : public BaseEnemy
    {
    public:
        explicit FlyingCheepCheep(diji::GameObject* ownerPtr, float horizontalSpeed);
        ~FlyingCheepCheep() noexcept override = default;

        void Start() override;
        void Update() override;
        void FixedUpdate() override;
        void OnDestroy() override;

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleStomp(const diji::Collider* other, const std::string& score) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        [[nodiscard]] int GetStompPoints() const override { return m_FlyingCheepCheepData.stompPoints; }

        void SetSpawnCounter(std::shared_ptr<int> spawnCounter) { m_SpawnCounter = std::move(spawnCounter); }

    private:
        const FlyingCheepCheepData& m_FlyingCheepCheepData = GameData::GetInstance().GetFlyingCheepCheepData();
        float m_VerticalSpeed = 0.0f;
        std::shared_ptr<int> m_SpawnCounter;

        void Kill();
        [[nodiscard]] bool IsBelowScreen() const;
    };
}
