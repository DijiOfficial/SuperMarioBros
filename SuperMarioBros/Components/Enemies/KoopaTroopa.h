#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "BaseEnemy.h"
#include "../../Interfaces/IShoveable.h"

namespace superMarioBros
{
    class KoopaTroopa final : public BaseEnemy, public IShoveable
    {
    public:
        explicit KoopaTroopa(diji::GameObject* ownerPtr, const bool isTurningAtLedges, const bool isFlying = false, const bool isBuzzyBeetle = false, const bool isFlyingHorizontally = false)
            : BaseEnemy{ ownerPtr }
            , m_IsTurningAtLedges{ isTurningAtLedges }
            , m_IsFlying{ isFlying }
            , m_IsFlyingHorizontally{ isFlyingHorizontally }
            , m_IsFireproof{ isBuzzyBeetle }
            , m_ShellFrame{ isBuzzyBeetle ? GameData::GetInstance().GetBuzzyBeetleData().shellFrame : m_KoopaData.shellFrame }
            , m_FlippedShellFrame{ isBuzzyBeetle ? GameData::GetInstance().GetBuzzyBeetleData().flippedShellFrame : m_KoopaData.flippedShellFrame }
            , m_ShellWakeFrameCount{ isBuzzyBeetle ? GameData::GetInstance().GetBuzzyBeetleData().shellWakeFrameCount : m_KoopaData.shellWakeFrameCount }
        {
        }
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
        bool IsMovingShell() const { return m_KoopaTroopaState == KoopaTroopaState::Bumped; }
    private:
        diji::TimerManager::TimerHandle m_TimerHandle{ std::numeric_limits<std::size_t>::max() };
        diji::Collider* m_EnemyColliderCompPtr = nullptr;
        diji::Transform* m_PlayerTransformCompPtr = nullptr;
        const KoopaData& m_KoopaData = GameData::GetInstance().GetKoopaData();
        int m_CurrentComboIndex = m_KoopaData.baseComboIndex;
        bool m_IsTurningAtLedges = false;
        bool m_IsFlying = false;
        bool m_IsFlyingHorizontally = false;
        bool m_IsFireproof = false;
        int m_ShellFrame = 0;
        int m_FlippedShellFrame = 0;
        int m_ShellWakeFrameCount = 0;
        sf::Vector2f m_FlightTop{};
        float m_FlightTime = 0.0f;
        bool m_IsShellFlipped = false;
        bool m_IsBumpHopping = false;

        enum class KoopaTroopaState : uint8_t
        {
            Alive,
            Stomped,
            Bumped,
            Flying,
            Hopping
        };
        KoopaTroopaState m_KoopaTroopaState = KoopaTroopaState::Alive;
        
        void HandleStomp();
        void StartFlying();
        void UpdateFlight();
        void UpdateHorizontalFlight();
        void StartHopping();
        void UpdateHop() const;
        void IgnoreBlocks() const;
        void LoseWings();
        void FacePlayer();
        void HandleBumped();
        void HandleStopBumpMovement();
        void LandBumpHop();

        void SetRespawnTimer();
        void SetShellAppearance() const;
        void UpdateFacingDirection() const;
        [[nodiscard]] bool IsAtLedge() const;
        [[nodiscard]] bool IsGroundBelow(float xOffset) const;
    };
}
