#pragma once
#include "BaseEnemy.h"

#include <memory>

namespace superMarioBros
{
    class CheepCheep final : public BaseEnemy
    {
    public:
        explicit CheepCheep(diji::GameObject* ownerPtr, bool isRed);
        ~CheepCheep() noexcept override = default;

        void Start() override;
        void Update() override;
        void FixedUpdate() override;
        void HandleStomp(const diji::Collider*, const std::string&) override {}
        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;

        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        void OnDestroy() override;

        void SetSpawnCounter(std::shared_ptr<int> spawnCounter) { m_SpawnCounter = std::move(spawnCounter); }

    private:
        const CheepCheepData& m_CheepCheepData = GameData::GetInstance().GetCheepCheepData();
        float m_SpawnY = 0.0f;
        float m_VerticalDirection = -1.0f;
        float m_FallSpeed = 0.0f;
        std::shared_ptr<int> m_SpawnCounter;

        [[nodiscard]] bool IsPastLeftEdge() const;
    };
}
