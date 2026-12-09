#include "PlayerInputManager.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimerManager.h"
#include "PlayerCharacter.h"
#include "PlayerInformation.h"
#include "PlayerStates.h"
#include "PlayerSwimming.h"
#include "../Other/LevelObjects/Vine.h"
#include "../PowerUps/FireBall.h"
#include "../../Singletons/GameManager.h"

#include <limits>

superMarioBros::PlayerInputManager::PlayerInputManager(diji::GameObject* ownerPtr)
    : Component{ ownerPtr }
{
}

void superMarioBros::PlayerInputManager::Init()
{
    m_SpriteRenderCompPtr = GetOwner()->GetComponent<diji::SpriteRenderComponent>();
    m_PlayerCharacterCompPtr = GetOwner()->GetComponent<PlayerCharacter>();
    m_PlayerSwimmingCompPtr = GetOwner()->GetComponent<PlayerSwimming>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_TransformCompPtr = GetOwner()->GetRootComponent();
    
    m_ColliderCompPtr->SetMaxVelocity(m_PlayerData.baseMaxVelocity);
}

void superMarioBros::PlayerInputManager::Update()
{
    if (m_IsJumpReleaseQueued && m_IsJumpHeldThisFrame == false)
        ClearJump();
    m_IsJumpReleaseQueued = false;

    CheckIfPlayerIsGrounded();
    UpdateCrouchHitbox();

    if (m_JumpBufferTimer > 0.0f)
    {
        m_JumpBufferTimer -= m_TimeSingletonInstance.GetDeltaTime();
        if (m_IsOnGround)
        {
            m_JumpBufferTimer = 0.0f;
            Jump();
        }
    }

    if (m_StoppedSprinting && m_PlayerSwimmingCompPtr->IsSwimming() == false)
        DecelerateAfterSprint();

    m_IsJumpHeldThisFrame = false;
}

void superMarioBros::PlayerInputManager::FixedUpdate()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused() || m_PlayerCharacterCompPtr->IsOnSpring())
    {
        m_IsBridgingGap = false;
        return;
    }

    CheckIfPlayerIsGrounded();

    m_PlayerSwimmingCompPtr->UpdateSwimmingMode();

    if (m_VineRegrabTimer > 0.0f)
        m_VineRegrabTimer -= diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();

    if (IsClimbing())
    {
        m_IsBridgingGap = false;
        UpdateClimbing();
        return;
    }

    if (m_OverlappingVinePtr != nullptr && m_VineRegrabTimer <= 0.0f && (m_IsOnGround == false || m_ClimbInput < 0.0f))
    {
        StartClimbing(m_OverlappingVinePtr);
        if (m_ClimbingVinePtr->GetWarpTargetMap().empty() == false)
            StartAutoClimb(std::numeric_limits<float>::lowest(), false);
        return;
    }

    if (m_MovementDirection != MovementDirection::None && m_PlayerSwimmingCompPtr->IsControlCutOff() == false)
    {
        const float multiplier = m_IsOnGround ? 1.0f : 0.75f;
        const sf::Vector2f direction = m_MovementDirection == MovementDirection::Right ? sf::Vector2f{ 1, 0 } : sf::Vector2f{ -1, 0 };
        // const float acceleration = diji::Helpers::isZero(m_CurrSpeed.x) ? m_Acceleration * 5.0f : m_Acceleration;
        m_ColliderCompPtr->ApplyForce(direction * m_Acceleration * multiplier);
    }

    if (m_IsPushedOutOfCeiling)
        m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_CeilingPushDirection * m_PlayerData.ceilingPushSpeed, m_ColliderCompPtr->GetVelocity().y });

    if (m_PlayerSwimmingCompPtr->IsSwimming())
    {
        m_IsBridgingGap = false;
        m_PlayerSwimmingCompPtr->ApplySwimPhysics(m_IsOnGround);
        return;
    }

    const float multiplier = 1 + (std::abs(m_CurrSpeed.x) / m_PlayerData.sprintMaxVelocity.x) * 0.25f;
    if (m_IsJumping)
    {
        m_JumpTime += diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();

        if (m_JumpTime < m_PlayerData.maxJumpTime)
            m_ColliderCompPtr->ApplyForce({ 0.0f, -m_PlayerData.jumpForce * 1.5f * multiplier });
    }
}

void superMarioBros::PlayerInputManager::LateUpdate()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;
    if (IsClimbing()) return;
    if (m_PlayerSwimmingCompPtr->UpdateAnimation(m_IsOnGround)) return;
    
    const PlayerStates::PlayerState currentState = m_PlayerCharacterCompPtr->GetCurrentState();
    // animator controller code
    // todo: EWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW
    if (m_PlayerCharacterCompPtr->IsSmallMario())
    {
        if (m_IsOnGround)
        {
            if (diji::Helpers::isZero(m_CurrSpeed.x) && m_IsAgainstCameraEdge == false)
            {
                if (currentState != PlayerStates::PlayerState::Idle)
                    m_PlayerCharacterCompPtr->ChangeState<IdleState>();
            }
            else
            {
                if (m_CurrSpeed.x < 0 && m_MovementDirection == MovementDirection::Right)
                {
                    if (currentState != PlayerStates::PlayerState::Drifting)
                        m_PlayerCharacterCompPtr->ChangeState<DriftingState>();
                }
                else if (m_CurrSpeed.x > 0 && m_MovementDirection == MovementDirection::Left)
                {
                    if (currentState != PlayerStates::PlayerState::Drifting)
                        m_PlayerCharacterCompPtr->ChangeState<DriftingState>();
                }
                else
                {
                    if (std::abs(m_CurrSpeed.x) > m_PlayerData.baseMaxVelocity.x)
                    {                               
                        if (currentState != PlayerStates::PlayerState::Running)
                            m_PlayerCharacterCompPtr->ChangeState<RunningState>();
                    }
                    else
                    {
                        if (currentState != PlayerStates::PlayerState::Walking)
                            m_PlayerCharacterCompPtr->ChangeState<WalkingState>();
                    }
                }
            }
        }
        else
        {
            if (currentState != PlayerStates::PlayerState::Jumping)
                m_PlayerCharacterCompPtr->ChangeState<JumpingState>();
        }
    }
    else if (currentState != PlayerStates::PlayerState::Growing)
    {

        if (m_PlayerCharacterCompPtr->IsFireMario())
        {
            if (m_PlayerCharacterCompPtr->HasCrouchHitbox() && m_IsPushedOutOfCeiling == false)
            {
                m_PlayerCharacterCompPtr->ChangeState<FireCrouchingState>();
            }
            else if (m_IsOnGround)
            {
                if (diji::Helpers::isZero(m_CurrSpeed.x))
                {
                    if (currentState != PlayerStates::PlayerState::BigIdle)
                        m_PlayerCharacterCompPtr->ChangeState<FireIdleState>();
                }
                else
                {
                    if (m_CurrSpeed.x < 0 && m_MovementDirection == MovementDirection::Right)
                    {
                        if (currentState != PlayerStates::PlayerState::BigDrifting)
                            m_PlayerCharacterCompPtr->ChangeState<FireDriftingState>();
                    }
                    else if (m_CurrSpeed.x > 0 && m_MovementDirection == MovementDirection::Left)
                    {
                        if (currentState != PlayerStates::PlayerState::BigDrifting)
                            m_PlayerCharacterCompPtr->ChangeState<FireDriftingState>();
                    }
                    else
                    {
                        if (std::abs(m_CurrSpeed.x) > m_PlayerData.baseMaxVelocity.x)
                        {                               
                            if (currentState != PlayerStates::PlayerState::BigRunning)
                                m_PlayerCharacterCompPtr->ChangeState<FireRunningState>();
                        }
                        else
                        {
                            if (currentState != PlayerStates::PlayerState::BigWalking)
                                m_PlayerCharacterCompPtr->ChangeState<FireWalkingState>();
                        }
                    }
                }
            }
            else
            {
                if (currentState != PlayerStates::PlayerState::BigJumping)
                    m_PlayerCharacterCompPtr->ChangeState<FireJumpingState>();
            }
        }
        else
        {
            if (m_PlayerCharacterCompPtr->HasCrouchHitbox() && m_IsPushedOutOfCeiling == false)
            {
                m_PlayerCharacterCompPtr->ChangeState<CrouchingState>();
            }
            else if (m_IsOnGround)
            {
                if (diji::Helpers::isZero(m_CurrSpeed.x))
                {
                    if (currentState != PlayerStates::PlayerState::BigIdle)
                        m_PlayerCharacterCompPtr->ChangeState<BigIdleState>();
                }
                else
                {
                    if (m_CurrSpeed.x < 0 && m_MovementDirection == MovementDirection::Right)
                    {
                        if (currentState != PlayerStates::PlayerState::BigDrifting)
                            m_PlayerCharacterCompPtr->ChangeState<BigDriftingState>();
                    }
                    else if (m_CurrSpeed.x > 0 && m_MovementDirection == MovementDirection::Left)
                    {
                        if (currentState != PlayerStates::PlayerState::BigDrifting)
                            m_PlayerCharacterCompPtr->ChangeState<BigDriftingState>();
                    }
                    else
                    {
                        if (std::abs(m_CurrSpeed.x) > m_PlayerData.baseMaxVelocity.x)
                        {                               
                            if (currentState != PlayerStates::PlayerState::BigRunning)
                                m_PlayerCharacterCompPtr->ChangeState<BigRunningState>();
                        }
                        else
                        {
                            if (currentState != PlayerStates::PlayerState::BigWalking)
                                m_PlayerCharacterCompPtr->ChangeState<BigWalkingState>();
                        }
                    }
                }
            }
            else
            {
                if (currentState != PlayerStates::PlayerState::BigJumping)
                    m_PlayerCharacterCompPtr->ChangeState<BigJumpingState>();
            }
        }
    }
}

void superMarioBros::PlayerInputManager::Move(const sf::Vector2f& direction)
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;

    if (diji::Helpers::isZero(direction.x) == false)
        MarkFirstMove();

    if (IsClimbing())
    {
        const MovementDirection pressedDirection = direction.x > 0.0f ? MovementDirection::Right : (direction.x < 0.0f ? MovementDirection::Left : MovementDirection::None);
        if (m_IsAutoClimbing || pressedDirection == MovementDirection::None || pressedDirection == m_MovementDirection)
            return;

        m_MovementDirection = pressedDirection;
        const bool isPressingAwayFromVine = (pressedDirection == MovementDirection::Left) == (m_ClimbSide < 0.0f);
        if (isPressingAwayFromVine == false)
        {
            m_ClimbSide = -m_ClimbSide;
            SnapToClimbSide();
            return;
        }

        StopClimbing();
    }

    if ((m_IsCrouched && m_IsOnGround) || m_IsPushedOutOfCeiling)
    {
        StopMove();
        return;
    }

    m_MovementDirection = direction.x > 0.0f ? MovementDirection::Right : (direction.x < 0.0f ? MovementDirection::Left : MovementDirection::None);

    if (m_MovementDirection != m_LookDirection)
    {
        m_LookDirection = m_MovementDirection;
        m_SpriteRenderCompPtr->InvertSprite();
    }
}

void superMarioBros::PlayerInputManager::StopMove()
{
    m_MovementDirection = MovementDirection::None;
}

void superMarioBros::PlayerInputManager::Jump()
{
    m_IsJumpHeldThisFrame = true;
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;
    MarkFirstMove();
    if (IsClimbing()) return;
    if (m_PlayerCharacterCompPtr->IsOnSpring())
    {
        m_PlayerCharacterCompPtr->QueueSpringSuperJump();
        return;
    }
    if (m_PlayerSwimmingCompPtr->IsSwimming())
    {
        m_PlayerSwimmingCompPtr->Stroke();
        return;
    }
    if (m_IsOnGround == false)
    {
        if (m_CanJump && m_IsJumping == false)
            m_JumpBufferTimer = m_PlayerData.jumpBufferTime;
        return;
    }
    if (m_IsJumping) return;
    if (m_CanJump == false) return;
    if (m_IsPushedOutOfCeiling) return;

    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, 0.0f });
    m_ColliderCompPtr->ApplyImpulse({ 0.0f, -m_PlayerData.jumpForce * 0.9f});
    m_IsOnGround = false;
    StopGapBridge();
    m_IsJumping = true;
    m_CanJump = false;
    m_JumpTime = 0.0f;
    m_JumpBufferTimer = 0.0f;
    m_MinJumpTime = m_PlayerData.maxJumpTime * 0.15f;
    
    const std::string sound = m_PlayerCharacterCompPtr->IsSmallMario() ? "sound/smb_jump-small.wav" : "sound/smb_jump-super.wav";
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(sound, false);
}

void superMarioBros::PlayerInputManager::SetClimbInput(const float direction, const bool isStart)
{
    if (isStart)
        m_ClimbInput = direction;
    else if (diji::Helpers::AreFloatEqual(m_ClimbInput, direction))
        m_ClimbInput = 0.0f;
}

void superMarioBros::PlayerInputManager::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "vine") return;

    m_OverlappingVinePtr = other->GetParent()->GetComponent<Vine>();
}

void superMarioBros::PlayerInputManager::OnTriggerExit(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "vine") return;

    if (m_OverlappingVinePtr == other->GetParent()->GetComponent<Vine>())
        m_OverlappingVinePtr = nullptr;
}

void superMarioBros::PlayerInputManager::StartClimbing(const Vine* vine)
{
    m_ClimbingVinePtr = vine;
    m_IsJumping = false;

    m_ClimbSide = m_TransformCompPtr->GetWorldPosition().x < vine->GetX() ? -1.0f : 1.0f;

    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    SnapToClimbSide();

    if (m_PlayerCharacterCompPtr->IsSmallMario())
        m_PlayerCharacterCompPtr->ChangeState<FlagPoleSlideState>();
    else if (m_PlayerCharacterCompPtr->IsFireMario())
        m_PlayerCharacterCompPtr->ChangeState<FireFlagPoleSlideState>();
    else
        m_PlayerCharacterCompPtr->ChangeState<BigFlagPoleSlideState>();
}

void superMarioBros::PlayerInputManager::StartVineArrival(const Vine* vine, const float targetY)
{
    StartClimbing(vine);
    StartAutoClimb(targetY, true);
}

void superMarioBros::PlayerInputManager::StartAutoClimb(const float targetY, const bool waitsForFullyGrownVine)
{
    m_AutoClimbTargetY = targetY;
    m_IsAutoClimbing = true;
    m_IsAutoClimbWaitingForVine = waitsForFullyGrownVine;

    m_CollisionResponseBeforeAutoClimb = m_ColliderCompPtr->GetCollisionResponse();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
    m_IsCollisionOffForAutoClimb = true;
}

void superMarioBros::PlayerInputManager::RestoreAutoClimbCollision()
{
    if (m_IsCollisionOffForAutoClimb == false) return;

    m_IsCollisionOffForAutoClimb = false;
    m_ColliderCompPtr->SetCollisionResponse(m_CollisionResponseBeforeAutoClimb);
}

void superMarioBros::PlayerInputManager::SnapToClimbSide()
{
    const MovementDirection facing = m_ClimbSide < 0.0f ? MovementDirection::Right : MovementDirection::Left;
    if (m_LookDirection != facing)
    {
        m_LookDirection = facing;
        m_SpriteRenderCompPtr->InvertSprite();
    }

    const float climbX = m_ClimbingVinePtr->GetX() + m_ClimbSide * GameData::GetInstance().GetVineData().climbOffsetX;
    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ climbX, m_TransformCompPtr->GetWorldPosition().y });
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::PlayerInputManager::UpdateClimbing()
{
    const VineData& vineData = GameData::GetInstance().GetVineData();
    const sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();

    float climbInput = m_ClimbInput;
    if (m_IsAutoClimbing)
    {
        if (position.y <= m_AutoClimbTargetY)
            m_IsAutoClimbing = false;
        else
            climbInput = m_IsAutoClimbWaitingForVine && m_ClimbingVinePtr->IsFullyGrown() == false ? 0.0f : -1.0f;
    }

    if (m_IsOnGround && climbInput > 0.0f)
    {
        StopClimbing();
        return;
    }

    float climbSpeed = climbInput * vineData.climbSpeed;

    const float playerTop = m_ColliderCompPtr->GetAABB().position.y;
    if (climbSpeed < 0.0f && playerTop <= m_ClimbingVinePtr->GetTopY())
    {
        if (m_ClimbingVinePtr->IsFullyGrown() && m_ClimbingVinePtr->GetWarpTargetMap().empty() == false)
        {
            TriggerVineWarp();
            return;
        }

        climbSpeed = 0.0f;
    }

    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, climbSpeed });

    if (diji::Helpers::isZero(climbSpeed))
        m_SpriteRenderCompPtr->Pause();
    else
        m_SpriteRenderCompPtr->Play();
}

void superMarioBros::PlayerInputManager::TriggerVineWarp()
{
    const std::string targetMap = m_ClimbingVinePtr->GetWarpTargetMap();
    m_ClimbingVinePtr = nullptr;
    m_IsAutoClimbing = false;
    RestoreAutoClimbCollision();
    m_VineRegrabTimer = GameData::GetInstance().GetVineData().regrabDelay;

    GameManager::GetInstance().TriggerWarp(diji::Directions::Up, targetMap, std::string{});
}

void superMarioBros::PlayerInputManager::StopClimbing()
{
    m_ClimbingVinePtr = nullptr;
    m_IsAutoClimbing = false;
    RestoreAutoClimbCollision();
    m_VineRegrabTimer = GameData::GetInstance().GetVineData().regrabDelay;

    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_SpriteRenderCompPtr->Play();
}

void superMarioBros::PlayerInputManager::ReleaseJump()
{
    m_IsJumpReleaseQueued = true;
}

void superMarioBros::PlayerInputManager::ClearJump()
{
    m_JumpBufferTimer = 0.0f;
    m_JumpTime = 0;
    m_CanJump = true;
    m_IsJumping = false;
    m_PlayerSwimmingCompPtr->ReleaseStroke();
}

void superMarioBros::PlayerInputManager::Sprint()
{
    if (m_IsOnGround == false || m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;
    if (m_PlayerSwimmingCompPtr->IsSwimming()) return;
    
    m_Acceleration = m_PlayerData.sprintAcceleration;
    m_ColliderCompPtr->SetMaxVelocity(m_PlayerData.sprintMaxVelocity);
    m_StoppedSprinting = false;
}

void superMarioBros::PlayerInputManager::StopSprint()
{
    if (m_PlayerCharacterCompPtr->IsDead()) return;
    
    m_Acceleration = m_PlayerData.baseAcceleration;
    m_StoppedSprinting = true;
    m_SprintDecelerationTimer = m_PlayerData.sprintDecelerationTime;
}

void superMarioBros::PlayerInputManager::Attack()
{
    if (m_CanAttack == false) return;
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;
    if (m_PlayerCharacterCompPtr->IsFireMario() == false) return;
    if (GameManager::GetInstance().CanSpawnFireball() == false) return;
    MarkFirstMove();

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_fireball.wav", false);

    // todo: use template instead
    auto fireBall = std::make_unique<diji::GameObject>();
    fireBall->SetObjectPosition({300, 500 });
    fireBall->AddComponent<diji::SpriteRenderComponent>("graphics/fireBall.png", sf::Vector2i{ 24,24 }, 4, 0.065f);
    fireBall->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ 24, 24 });
    fireBall->AddComponent<FireBall>(m_ColliderCompPtr, m_LookDirection != MovementDirection::Left);

    diji::SceneManager::GetInstance().SpawnGameObject("Y_fireBall", std::move(fireBall), m_TransformCompPtr->GetWorldPosition() + sf::Vector2f{ m_LookDirection == MovementDirection::Left ? -30.0f : 30.0f, -10.0f });
    m_PlayerCharacterCompPtr->ChangeState<ThrowingFireballState>();

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_PlayerCharacterCompPtr->ChangeState<FireIdleState>();
    }, 0.14f, false);

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_CanAttack = true;
    }, m_PlayerData.fireballCooldown, false);

    GameManager::GetInstance().FireballAdded();
    m_CanAttack = false;
}

void superMarioBros::PlayerInputManager::Crouch(const bool isStart)
{
    if (isStart == false)
    {
        m_IsCrouched = false;
        return;
    }
    m_IsCrouched = true;

    StopMove();

    if (m_StoppedSprinting == false)
        StopSprint();
}

void superMarioBros::PlayerInputManager::UpdateCrouchHitbox()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;

    if (m_PlayerCharacterCompPtr->IsSmallMario())
    {
        m_IsPushedOutOfCeiling = false;
        return;
    }

    if (m_IsCrouched)
    {
        m_IsPushedOutOfCeiling = false;
        if (m_PlayerCharacterCompPtr->HasCrouchHitbox() == false)
            m_PlayerCharacterCompPtr->SetCrouchHitbox(true);
        return;
    }

    if (m_PlayerCharacterCompPtr->HasCrouchHitbox() == false || m_IsOnGround == false)
        return;

    const float pushDirection = FindCeilingPushDirection();
    if (diji::Helpers::isZero(pushDirection) == false)
    {
        if (m_IsPushedOutOfCeiling == false)
            m_CeilingPushDirection = pushDirection;

        m_IsPushedOutOfCeiling = true;
        return;
    }

    m_IsPushedOutOfCeiling = false;
    m_PlayerCharacterCompPtr->SetCrouchHitbox(false);
}

float superMarioBros::PlayerInputManager::FindCeilingPushDirection() const
{
    const sf::FloatRect crouchAABB = m_ColliderCompPtr->GetAABB();
    const float standingExtraHeight = m_PlayerData.bigHeight - crouchAABB.size.y;
    const sf::FloatRect ceilingArea{ sf::Vector2f{ crouchAABB.position.x + 1.0f, crouchAABB.position.y - standingExtraHeight }, sf::Vector2f{ crouchAABB.size.x - 2.0f, standingExtraHeight } };

    std::vector<const diji::Collider*> hits;
    diji::SceneManager::GetInstance().GetPhysicsWorld()->OverlapAABB(ceilingArea, hits, m_ColliderCompPtr);

    std::optional<sf::FloatRect> blockingAABB;
    for (const diji::Collider* hit : hits)
    {
        if (hit->GetCollisionResponse() != diji::Collider::CollisionResponse::Block) continue;
        if (GROUND_TAGS.contains(hit->GetTag()) == false) continue;

        blockingAABB = blockingAABB.has_value() ? diji::PhysicsWorld::UnionAABB(*blockingAABB, hit->GetAABB()) : hit->GetAABB();
    }

    if (blockingAABB.has_value() == false)
        return 0.0f;

    const float playerCenterX = crouchAABB.getCenter().x;
    const float distanceToLeft = playerCenterX - diji::PhysicsWorld::Left(*blockingAABB);
    const float distanceToRight = diji::PhysicsWorld::Right(*blockingAABB) - playerCenterX;
    return distanceToLeft < distanceToRight ? -1.0f : 1.0f;
}

void superMarioBros::PlayerInputManager::Bump()
{
    m_IsJumping = false;
    m_JumpTime = m_PlayerData.maxJumpTime;
    m_MinJumpTime = 0.0f;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, 0.0f });
    m_ColliderCompPtr->ApplyImpulse(sf::Vector2f{ 0, m_PlayerData.jumpForce * 0.10f });
}

void superMarioBros::PlayerInputManager::DecelerateAfterSprint()
{
    if (m_SprintDecelerationTimer > 0.0f)
    {
        // Calculate interpolation factor (alpha) from 0 to 1
        const float t = diji::Helpers::clamp01(m_SprintDecelerationTimer / m_PlayerData.sprintDecelerationTime);

        // Interpolate from sprint to base velocity
        const sf::Vector2f newVel = diji::Helpers::lerp(m_PlayerData.sprintMaxVelocity, m_PlayerData.baseMaxVelocity, 1.0f - t);

        m_ColliderCompPtr->SetMaxVelocity(newVel);
        m_SprintDecelerationTimer -= m_TimeSingletonInstance.GetDeltaTime();
    }
    else
    {
        m_StoppedSprinting = false;
        m_ColliderCompPtr->SetMaxVelocity(m_PlayerData.baseMaxVelocity);
    }
}

void superMarioBros::PlayerInputManager::MarkFirstMove()
{
    if (m_HasMadeFirstMove)
        return;

    m_HasMadeFirstMove = true;
    OnFirstMoveEvent.Broadcast();
}

void superMarioBros::PlayerInputManager::CheckIfPlayerIsGrounded()
{
    const bool hadGroundBelow = m_HasGroundBelow;
    DetectGroundBelow();

    if (m_HasGroundBelow)
        m_LastGroundedBottom = diji::PhysicsWorld::Bottom(m_ColliderCompPtr->GetAABB());

    if (m_IsBridgingGap)
    {
        const float bridgedDistance = std::abs(m_TransformCompPtr->GetWorldPosition().x - m_GapBridgeStartX);
        const bool isTooSlow = std::abs(m_ColliderCompPtr->GetVelocity().x) < m_PlayerData.gapBridgeMinSpeed;
        if (m_HasGroundBelow || m_IsJumping || isTooSlow || bridgedDistance > m_PlayerData.gapBridgeDistance)
            StopGapBridge();
    }
    else if (hadGroundBelow && m_HasGroundBelow == false && CanBridgeGap())
    {
        StartGapBridge();
    }

    m_IsOnGround = m_HasGroundBelow || m_IsBridgingGap;
}

bool superMarioBros::PlayerInputManager::CanBridgeGap() const
{
    if (m_IsJumping || IsClimbing() || m_PlayerSwimmingCompPtr->IsSwimming()) return false;
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused() || m_PlayerCharacterCompPtr->IsOnSpring()) return false;

    return std::abs(m_ColliderCompPtr->GetVelocity().x) >= m_PlayerData.gapBridgeMinSpeed;
}

void superMarioBros::PlayerInputManager::StartGapBridge()
{
    m_IsBridgingGap = true;

    const sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    m_GapBridgeStartX = position.x;

    const float sink = diji::PhysicsWorld::Bottom(m_ColliderCompPtr->GetAABB()) - m_LastGroundedBottom;
    if (sink > 0.0f)
    {
        m_TransformCompPtr->SetWorldPosition(position - sf::Vector2f{ 0.0f, sink });
        m_ColliderCompPtr->SyncTransform();
    }

    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, 0.0f });
}

void superMarioBros::PlayerInputManager::StopGapBridge()
{
    if (m_IsBridgingGap == false) return;

    m_IsBridgingGap = false;
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_IsOnGround = m_HasGroundBelow;
}

void superMarioBros::PlayerInputManager::DetectGroundBelow()
{
    m_CurrSpeed = m_ColliderCompPtr->GetVelocity();
    
    // if(!diji::Helpers::isZero(m_CurrSpeed.y)) return;

    if (m_PlayerCharacterCompPtr->IsOnSpring())
    {
        m_HasGroundBelow = true;
        return;
    }

    const sf::FloatRect aabb = m_ColliderCompPtr->GetAABB();
    constexpr sf::Vector2f dir = { 0, 1 };
    const float rayY = aabb.position.y + aabb.size.y - m_PlayerData.groundRayInset;
    const sf::Vector2f bottomLeft = { aabb.position.x + m_PlayerData.rayEdgeInset, rayY };
    const sf::Vector2f bottomRight = { aabb.position.x + aabb.size.x - m_PlayerData.rayEdgeInset, rayY };
    
    if (const auto hit =  diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(bottomLeft, dir, 10.0f, m_ColliderCompPtr, true))
    {
        if (hit->info.hasCollision && GROUND_TAGS.contains(hit->collider->GetTag()))
        {
            m_HasGroundBelow = true;
            return;
        }
    }

    if (const auto hit =  diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(bottomRight, dir, 10.0f, m_ColliderCompPtr, true))
    {
        if (hit->info.hasCollision && GROUND_TAGS.contains(hit->collider->GetTag()))
        {
            m_HasGroundBelow = true;
            return;
        }
    }
        
    m_HasGroundBelow = false;
}