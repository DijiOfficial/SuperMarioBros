#pragma once
#include "BaseEnemy.h"

#include <memory>

namespace superMarioBros
{
    class Spiny final : public BaseEnemy
    {
    public:
        explicit Spiny(diji::GameObject* ownerPtr, bool isEgg);
        ~Spiny() noexcept override = default;

        void Start() override;
        void FixedUpdate() override;
        void OnDestroy() override;

        void OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleStomp(const diji::Collider*, const std::string&) override {}
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;

        void SetSpawnCounter(std::shared_ptr<int> spawnCounter) { m_SpawnCounter = std::move(spawnCounter); }
        [[nodiscard]] bool IsEgg() const { return m_IsEgg; }

    private:
        const SpinyData& m_SpinyData = GameData::GetInstance().GetSpinyData();
        std::shared_ptr<int> m_SpawnCounter;
        float m_VerticalSpeed = 0.0f;
        bool m_IsEgg;

        void Hatch();
        void SetWalkDirection(bool isWalkingRight);
        void SetAnimation(int startingFrame) const;
    };
}
