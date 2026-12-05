#pragma once
#include "BaseEnemy.h"

namespace superMarioBros
{
    class SwimmingEnemy : public BaseEnemy
    {
    public:
        explicit SwimmingEnemy(diji::GameObject* ownerPtr, int points, float despawnMargin);
        ~SwimmingEnemy() noexcept override = default;

        void Update() override;
        void FixedUpdate() override;
        void HandleStomp(const diji::Collider*, const std::string&) override {}
        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;

        void Kill(bool isBumpingLeft, const bool addPoints = true) override;

    protected:
        virtual void Swim(float deltaTime) = 0;

    private:
        int m_Points = 0;
        float m_DespawnMargin = 0.0f;
        float m_FallSpeed = 0.0f;

        [[nodiscard]] bool IsPastLeftEdge() const;
    };
}
