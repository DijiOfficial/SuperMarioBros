#pragma once
#include "BaseEnemy.h"
#include "Engine/Interfaces/EventSystem.h"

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

        void MarkAsCannonBullet();
        [[nodiscard]] static int GetCannonBulletCount() { return m_CannonBulletCount; }
        static void ResetCannonBulletCount() { m_CannonBulletCount = 0; }

        diji::Event<> OnDestroyedEvent;

    private:
        inline static int m_CannonBulletCount = 0;
        const BulletBillData& m_BulletBillData = GameData::GetInstance().GetBulletBillData();
        float m_VerticalSpeed = 0.0f;
        bool m_IsCannonBullet = false;

        void StartFalling(bool isFlipped);
        [[nodiscard]] bool IsOffScreen() const;
    };
}
