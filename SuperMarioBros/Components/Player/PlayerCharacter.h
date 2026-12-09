#pragma once
#include "Engine/Collision/Collider.h"
#include "Engine/Components/Component.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "PlayerStates.h"
#include "../../Interfaces/IPowerUp.h"
#include "../../Interfaces/ISpringBouncable.h"
#include "../../Singletons/GameData.h"

#include <functional>
#include <string>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    enum class Directions;
    class Timeline;
    class SpriteRenderComponent;
    class Transform;
    class Camera;
    class Collider;
}

namespace superMarioBros
{
    class PlayerStates;

    class PlayerCharacter final : public diji::Component, public IPowerUp, public ISpringBouncable
    {
    public:
        explicit PlayerCharacter(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~PlayerCharacter() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;
        
        void Update() override;
        void FixedUpdate() override;
        void LateUpdate() override;

        void OnDisable() override {}
        void OnDestroy() override {}

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&) override;
        void OnHitEvent(const diji::Collider* other, const diji::CollisionInfo&) override;

        void PausePlayer() { m_IsPaused = true; }
        void SetTransitionState();
        void KillPlayer() { OnFallingInHoleEvent.Broadcast(); HandleDeathSequence(); }
        void OnPowerUpCollected(PowerUpType power) override;
        void LinkLevelObjects();
        void SetCrouchHitbox(bool isCrouched);
        void ApplyBigCollider() const;
        void HitByHazard();
        void OnSpringLanded(const diji::Collider* springCollider) override;
        void OnSpringMoved(float offsetY, bool isSuperJumpWindow) override;
        void LaunchFromSpring(float normalSpeed, float superSpeed) override;
        void QueueSpringSuperJump();
        [[nodiscard]] bool IsOnSpring() const { return m_SpringColliderPtr != nullptr; }
        void FreezeForCastleEnding();
        void WalkTo(float targetX, const std::function<void()>& onArrived);

        template <typename T, typename... Args>
        void ChangeState(Args&&... args)
        {
            static_assert(std::is_base_of_v<PlayerStates, T>,"T must derive from PlayerStates");

            m_CurrentStateUPtr = std::make_unique<T>(std::forward<Args>(args)...);
            m_CurrentStateUPtr->OnEnter(GetOwner());
        }

        [[nodiscard]] PlayerStates::PlayerState GetCurrentState() const { return m_CurrentStateUPtr->GetState(); }
        [[nodiscard]] bool IsDead() const { return m_IsDead; }
        [[nodiscard]] bool IsPaused() const { return m_IsPaused; }
        [[nodiscard]] bool IsDeadOrPaused() const { return m_IsDead || m_IsPaused; }
        [[nodiscard]] bool IsSmallMario() const { return m_PowerUpState == PowerUpState::Small; }
        [[nodiscard]] bool IsFireMario() const { return m_PowerUpState == PowerUpState::Fire; }
        [[nodiscard]] bool HasCrouchHitbox() const { return m_HasCrouchHitbox; }

        diji::Event<> OnHitByEnemyEvent;
        diji::Event<> OnFallingInHoleEvent;
        diji::Event<const diji::Collider*, const std::string&> OnEnemyStompedEvent;
        diji::Event<bool> OnPoweringUpEvent;
        diji::Event<> OnLevelFinishedEvent;
        diji::Event<> OnCastleReachedEvent;
        diji::Event<bool> OnPipeTransitionEvent;
        diji::Event<> OnPipeExitStartedEvent;

    private:
        const diji::TimeSingleton& m_TimeSingletonInstance = diji::TimeSingleton::GetInstance();
        const PlayerData& m_PlayerData = GameData::GetInstance().GetPlayerData();
        std::unique_ptr<PlayerStates> m_CurrentStateUPtr = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderCompPtr = nullptr;
        diji::Timeline* m_FlagPoleTimelinePtr = nullptr;
        diji::Timeline* m_PipeTimelinePtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::Collider* m_ColliderCompPtr = nullptr;

        sf::Vector2f m_FlagCenter = { 0.0f, 0.0f };
        const diji::Collider* m_SpringColliderPtr = nullptr;
        float m_SpringRestY = 0.0f;
        float m_SpringStoredVelocityX = 0.0f;
        float m_SpringLaunchSpeed = 0.0f;
        float m_SpringNormalMaxSpeedY = 0.0f;
        bool m_IsSpringSuperJumpWindow = false;
        bool m_HasSpringSuperJump = false;

        enum class PowerUpState : uint8_t
        {
            Small = 0,
            Big,
            Fire,
        };
        PowerUpState m_PowerUpState = PowerUpState::Small;
        
        int m_BounceScoreMultiplier = 1;
        diji::Collider::CollisionResponse m_PreviousCollisionResponse = diji::Collider::CollisionResponse::Block;

        float m_InvincibilityTimer = 0.0f;
        float m_InvincibilityRenderTimer = 0.0f;
        float m_StarPowerTimer = 0.0f;
        bool m_IsDead = false;
        bool m_IsPaused = false;
        bool m_IsInvincible = true;
        bool m_IsStartPoweredUp = false;
        bool m_IsFlagTriggered = false;
        bool m_HasStompedThisStep = false;
        bool m_HasCrouchHitbox = false;
        bool m_IsDebugGodMode = false;
        // bool m_WasGodModeKeyDown = false;

        void HandleDeathSequence();
        void PlayDeathSequence() const;
        void LoadPosition() const;
        void PlayGrowthAnimation();
        void PlayShrinkAnimation();
        void HandlePowerUpCollision();
        void InvisibilityFlash();
        void CheckEnemyStomp();
        void StompEnemy(const diji::Collider* other);
        void StompKoopa(const diji::Collider* other);
        void PlayFireTransitionAnimation();
        void HandleStarPickup();
        void UpdateStarPowerShader();
        void HandleLevelCompletion(const sf::Vector2f& center);
        void StopFlagAnimAndMoveToCastle();
        void FreezeForLevelEnd();
        void ApplySpringLaunchSpeedCap();
        void EnterWalkingState();
        void EnterIdleState();
        [[nodiscard]] float SelectLevelEndCastle(float startX) const;
        void CheckForSavedState();
        void HitByEnemy();
        bool IsValidStomp(const diji::Collider* other) const;
        void PlayPipeTransitionAnimation(diji::Directions pipeEntranceDirection);
        void MoveThroughPipe(const sf::Vector2f& direction, float distance, float playerSize, bool isExitingPipe, const std::function<void()>& onFinished);
        void EndPipeTransition();
        void UpdatePipeVisibility(float depthInPipe, float playerSize) const;
        void TeleportPlayer(const sf::Vector2f& position) const;
        void StartVineArrival(const sf::Vector2f& arrivalPosition);
        void ReturnFromDropZone();
        [[nodiscard]] float GetPlayerHeight() const;
    };
}
