#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "BaseEnemy.h"
#include "../../Interfaces/IShoveable.h"

namespace superMarioBros
{
    class KoopaTroopa final : public BaseEnemy, public IShoveable
    {
    public:
        explicit KoopaTroopa(diji::GameObject* ownerPtr, const bool isTurningAtLedges) : BaseEnemy{ ownerPtr }, m_IsTurningAtLedges{ isTurningAtLedges } {}
        ~KoopaTroopa() noexcept override = default;

        void Start() override;
        void FixedUpdate() override;

        void HandleStomp(const diji::Collider* other, const std::string& score) override;
        void OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void OnTriggerExit(const diji::Collider* other, const diji::CollisionInfo&) override;
        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&) override;

        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        void Shove(bool isShovingLeft) override;

        bool IsStomped() const { return m_KoopaTroopaState == KoopaTroopaState::Stomped; }
    private:
        diji::TimerManager::TimerHandle m_TimerHandle{ std::numeric_limits<std::size_t>::max() };
        diji::Collider* m_EnemyColliderCompPtr = nullptr;
        const KoopaData& m_KoopaData = GameData::GetInstance().GetKoopaData();
        int m_CurrentComboIndex = m_KoopaData.baseComboIndex;
        bool m_IsTurningAtLedges = false;

        enum class KoopaTroopaState : uint8_t
        {
            Alive,
            Stomped,
            Bumped
        };
        KoopaTroopaState m_KoopaTroopaState = KoopaTroopaState::Alive;
        
        void HandleStomp();
        void HandleBumped();
        void HandleStopBumpMovement();

        void SetRespawnTimer();
        void SetShellAppearance() const;
        void UpdateFacingDirection() const;
        [[nodiscard]] bool IsAtLedge() const;
        [[nodiscard]] bool IsGroundBelow(float xOffset) const;
    };
}
