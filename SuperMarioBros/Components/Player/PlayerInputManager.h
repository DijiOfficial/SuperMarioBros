#pragma once
#include "Engine/Collision/Collider.h"
#include "Engine/Components/Component.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Singletons/GameData.h"

namespace diji
{
    class Transform;
    class SpriteRenderComponent;
}

namespace superMarioBros
{
    class PlayerCharacter;
    class PlayerStates;
    class PlayerSwimming;
    class Vine;
    
    class PlayerInputManager final : public diji::Component
    {
    public:
        explicit PlayerInputManager(diji::GameObject* ownerPtr);
        ~PlayerInputManager() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}
            
        void Update() override;
        void FixedUpdate() override;
        void LateUpdate() override;

        void OnDisable() override {}
        void OnDestroy() override {}

        void SetAgainstCameraEdge(const bool isAgainst) { m_IsAgainstCameraEdge = isAgainst; }
        void Move(const sf::Vector2f& direction);
        void StopMove();
        void Jump();
        void ReleaseJump();
        void ClearJump();
        void Sprint();
        void StopSprint();
        void Attack();
        void Crouch(bool isStart);
        void Bump();
        void SetClimbInput(float direction, bool isStart);
        void StartVineArrival(const Vine* vine, float targetY);
        [[nodiscard]] bool IsOnGround() const { return m_IsOnGround; }
        [[nodiscard]] bool HasMadeFirstMove() const { return m_HasMadeFirstMove; }
        [[nodiscard]] bool IsLookingRight() const { return m_LookDirection == MovementDirection::Right; }
        [[nodiscard]] bool IsClimbing() const { return m_ClimbingVinePtr != nullptr; }
        [[nodiscard]] bool IsCollisionOffForAutoClimb() const { return m_IsCollisionOffForAutoClimb; }
        [[nodiscard]] bool IsJumping() const { return m_IsJumping; }

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&) override;
        void OnTriggerExit(const diji::Collider* other, const diji::CollisionInfo&) override;

        diji::Event<> OnFirstMoveEvent;

    private:
        const diji::TimeSingleton& m_TimeSingletonInstance = diji::TimeSingleton::GetInstance();
        const PlayerData& m_PlayerData = GameData::GetInstance().GetPlayerData();
        diji::SpriteRenderComponent* m_SpriteRenderCompPtr = nullptr;
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        PlayerSwimming* m_PlayerSwimmingCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::Collider* m_ColliderCompPtr = nullptr;

        sf::Vector2f m_CurrSpeed = { 0.0f, 0.0f };

        enum class MovementDirection : uint8_t
        {
            Left,
            Right,
            None,
        };
        MovementDirection m_MovementDirection = MovementDirection::None;
        MovementDirection m_LookDirection = MovementDirection::Right;

        bool m_IsOnGround = false;
        bool m_IsJumping = false;
        bool m_IsCrouched = false;
        bool m_StoppedSprinting = false;
        bool m_CanJump = true;
        bool m_IsJumpReleaseQueued = false;
        bool m_IsJumpHeldThisFrame = false;
        bool m_CanAttack = true;
        bool m_IsAgainstCameraEdge = false;
        bool m_IsPushedOutOfCeiling = false;
        bool m_HasMadeFirstMove = false;
        bool m_HasGroundBelow = false;
        bool m_IsBridgingGap = false;
        float m_GapBridgeStartX = 0.0f;
        float m_LastGroundedBottom = 0.0f;

        float m_Acceleration = m_PlayerData.baseAcceleration;
        float m_JumpTime = 0.0f;
        float m_MinJumpTime = m_PlayerData.minJumpTime;
        float m_JumpBufferTimer = 0.0f;
        float m_SprintDecelerationTimer = 0.0f;
        float m_CeilingPushDirection = 0.0f;

        const Vine* m_OverlappingVinePtr = nullptr;
        const Vine* m_ClimbingVinePtr = nullptr;
        float m_ClimbInput = 0.0f;
        float m_VineRegrabTimer = 0.0f;
        float m_ClimbSide = -1.0f;
        float m_AutoClimbTargetY = 0.0f;
        bool m_IsAutoClimbing = false;
        bool m_IsAutoClimbWaitingForVine = false;
        bool m_IsCollisionOffForAutoClimb = false;
        diji::Collider::CollisionResponse m_CollisionResponseBeforeAutoClimb = diji::Collider::CollisionResponse::Block;

        void DecelerateAfterSprint();
        void StartClimbing(const Vine* vine);
        void UpdateClimbing();
        void StopClimbing();
        void SnapToClimbSide();
        void StartAutoClimb(float targetY, bool waitsForFullyGrownVine);
        void TriggerVineWarp();
        void RestoreAutoClimbCollision();
        void CheckIfPlayerIsGrounded();
        void DetectGroundBelow();
        void StartGapBridge();
        void StopGapBridge();
        [[nodiscard]] bool CanBridgeGap() const;
        void MarkFirstMove();
        void UpdateCrouchHitbox();
        [[nodiscard]] float FindCeilingPushDirection() const;
    };
}
