#pragma once
#include "BaseEnemy.h"

#include <memory>

namespace superMarioBros
{
    class BulletBill final : public BaseEnemy
    {
    public:
        explicit BulletBill(diji::GameObject* ownerPtr, float horizontalSpeed);
        ~BulletBill() noexcept override = default;

        void Start() override;
        void Update() override;
        void FixedUpdate() override;
        void OnDestroy() override;

        void HandleStomp(const diji::Collider* other, const std::string& score) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        [[nodiscard]] int GetStompPoints() const override { return m_BulletBillData.stompPoints; }

        void SetBulletCounter(std::shared_ptr<int> bulletCounter) { m_BulletCounter = std::move(bulletCounter); }

    private:
        const BulletBillData& m_BulletBillData = GameData::GetInstance().GetBulletBillData();
        float m_VerticalSpeed = 0.0f;
        std::shared_ptr<int> m_BulletCounter;

        void StartFalling(bool isFlipped);
        [[nodiscard]] bool IsOffScreen() const;
    };
}
