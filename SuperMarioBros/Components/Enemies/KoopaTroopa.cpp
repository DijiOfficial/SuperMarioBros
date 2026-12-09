#include "KoopaTroopa.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../Player/PlayerInformation.h"
#include "../../Helpers/MarioHelpers.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <cmath>
#include <numbers>

void superMarioBros::KoopaTroopa::Start()
{
    BaseEnemy::Start();
    
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    m_EnemyColliderCompPtr = player->GetComponent<diji::Collider>();
    m_PlayerTransformCompPtr = player->GetRootComponent();

    if (m_IsFlying == false)
        return;

    if (m_IsTurningAtLedges || m_IsFlyingHorizontally)
        StartFlying();
    else
        StartHopping();
}

void superMarioBros::KoopaTroopa::FixedUpdate()
{
    if (m_KoopaTroopaState == KoopaTroopaState::Flying)
    {
        UpdateFlight();
        return;
    }

    if (m_KoopaTroopaState == KoopaTroopaState::Hopping)
    {
        UpdateHop();
        return;
    }

    if (m_IsBumpHopping && m_ColliderCompPtr->GetVelocity().y >= 0.0f && IsGroundBelow(0.0f))
        LandBumpHop();

    if (IsAtLedge())
    {
        m_Speed = -m_Speed;
        UpdateFacingDirection();
    }

    BaseEnemy::FixedUpdate();
}

void superMarioBros::KoopaTroopa::HandleStomp(const diji::Collider* other, const std::string& score)
{
    if (other != m_ColliderCompPtr) return;
    switch (m_KoopaTroopaState)
    {
    case KoopaTroopaState::Flying:
    case KoopaTroopaState::Hopping:
        LoseWings();
        break;
    case KoopaTroopaState::Alive:
        HandleStomp();
        break;
    case KoopaTroopaState::Stomped:
        HandleBumped();
        break;
    case KoopaTroopaState::Bumped:
        HandleStopBumpMovement();
        break;
    }

    m_Paused = false;
    SpawnPointsText(score);
}

void superMarioBros::KoopaTroopa::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo)
{
    if (m_Paused) return;
    if (other->GetTag() == "fireBall")
    {
        if (m_IsFireproof)
            return;

        return Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
    }

    if (diji::Helpers::isZero(hitInfo.normal.x))
        return;

    m_Speed = (hitInfo.normal.x < 0.0f) ? -std::abs(m_Speed) : std::abs(m_Speed);
    UpdateFacingDirection();
}

void superMarioBros::KoopaTroopa::OnTriggerExit(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "player") return;
    
    if (m_KoopaTroopaState == KoopaTroopaState::Bumped)
        m_ColliderCompPtr->ClearOverlappedCollider(m_EnemyColliderCompPtr);
}

void superMarioBros::KoopaTroopa::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() == "fireBall")
    {
        if (m_IsFireproof)
            return;

        return Kill(other->GetPosition().x < m_TransformCompPtr->GetWorldPosition().x);
    }

    if (m_KoopaTroopaState != KoopaTroopaState::Bumped) return;
    
    if (other->GetTag() == "enemy" || other->GetTag() == "koopa" || other->GetTag() == "spiny")
    {
        const auto enemyInterface = diji::InterfaceRegistry::GetInterface<IKillable>(other->GetParent());
        enemyInterface->Kill(m_TransformCompPtr->GetWorldPosition().x > other->GetPosition().x, false);

        SpawnPointsText(MarioHelpers::GetStompPointsAsString(m_CurrentComboIndex));
        ++m_CurrentComboIndex;
    }
}

void superMarioBros::KoopaTroopa::HandleBumpedBehavior(const bool, const bool addPoints)
{
    if (m_IsDead) return;

    if (m_KoopaTroopaState == KoopaTroopaState::Flying || m_KoopaTroopaState == KoopaTroopaState::Hopping)
        LoseWings();

    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
    SetRespawnTimer();

    m_CurrentComboIndex = m_KoopaData.baseComboIndex;
    m_ColliderCompPtr->ClearAllOverlappedCollider();
    m_ColliderCompPtr->OverlapCollider(m_EnemyColliderCompPtr);
    m_ColliderCompPtr->SetStatic(false);
    m_ColliderCompPtr->SetIsMoveable(true);
    m_KoopaTroopaState = KoopaTroopaState::Stomped;

    m_IsShellFlipped = true;
    SetShellAppearance();

    const bool isPlayerOnLeft = m_PlayerTransformCompPtr->GetWorldPosition().x < m_TransformCompPtr->GetWorldPosition().x;
    m_Speed = isPlayerOnLeft ? m_KoopaData.bumpHopVelocity.x : -m_KoopaData.bumpHopVelocity.x;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_Speed, m_KoopaData.bumpHopVelocity.y });
    m_IsBumpHopping = true;
    m_Paused = false;

    if (addPoints == false) return;
    SpawnPointsText("100");
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(100);
    // m_TransformCompPtr->SetRotation(180.0f);
    // GetOwner()->GetComponent<diji::SpriteRenderComponent>()->Pause();
    //
    // const sf::Vector2f impulse = isBumpingLeft ? sf::Vector2f{-300.0f, -1200.0f} : sf::Vector2f{300.0f, -1200.0f};
    // m_ColliderCompPtr->ApplyImpulse(impulse);
    // m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    // m_Paused = true;
    //
    // GameManager::SpawnPointsText(m_TransformCompPtr->GetPosition(), "100");
    // GameManager::GetInstance().OnScoreAddedEvent.Broadcast(100);
    // m_IsDead = true;
}

void superMarioBros::KoopaTroopa::Kill(const bool isBumpingLeft, const bool)
{
    if (m_IsDead) return;
    m_IsDead = true;
    
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    
    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->SetStartingFrame(m_ShellFrame, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(0);
    m_SpriteRenderCompPtr->SetFrameDuration(0.1f);
    m_SpriteRenderCompPtr->SetLooping(false);
    m_SpriteRenderCompPtr->Pause();
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();

    m_ColliderCompPtr->SetIsMoveable(true);
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->ClearAllOverlappedCollider();
    const sf::Vector2f impulse = isBumpingLeft ? sf::Vector2f{ -m_KoopaData.killImpulse.x, m_KoopaData.killImpulse.y } : m_KoopaData.killImpulse;
    m_ColliderCompPtr->ApplyImpulse(impulse);
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
    m_Paused = true;
    
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), "200");
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(200);

    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
}

void superMarioBros::KoopaTroopa::Shove(const bool isShovingLeft)
{
    m_Speed = isShovingLeft ? -m_KoopaData.shellSpeed : m_KoopaData.shellSpeed;
    m_Paused = false;
}

void superMarioBros::KoopaTroopa::StartFlying()
{
    m_KoopaTroopaState = KoopaTroopaState::Flying;
    m_FlightTop = m_TransformCompPtr->GetWorldPosition();
    m_FlightTime = 0.0f;

    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetIsMoveable(false);
    m_ColliderCompPtr->SetCanSleep(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });

    m_SpriteRenderCompPtr->SetStartingFrame(2, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(2);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();

    FacePlayer();
}

void superMarioBros::KoopaTroopa::UpdateFlight()
{
    if (m_IsFlyingHorizontally)
    {
        UpdateHorizontalFlight();
        return;
    }

    FacePlayer();
    if (m_Paused)
        return;

    m_FlightTime += diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    const float phase = m_FlightTime / m_KoopaData.flightPeriod * 2.0f * std::numbers::pi_v<float>;
    const float drop = m_KoopaData.flightRange * (1.0f - std::cos(phase)) * 0.5f;

    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ m_FlightTop.x, m_FlightTop.y + drop });
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::KoopaTroopa::UpdateHorizontalFlight()
{
    if (m_Paused)
        return;

    m_FlightTime += diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    const float phase = m_FlightTime / m_KoopaData.horizontalFlightPeriod * 2.0f * std::numbers::pi_v<float>;
    const float offsetX = -m_KoopaData.horizontalFlightRange * (1.0f - std::cos(phase)) * 0.5f;
    const float swayPhase = std::fmod(m_FlightTime / m_KoopaData.flightSwayPeriod, 1.0f);
    const float offsetY = m_KoopaData.flightSwayRange * (1.0f - std::abs(2.0f * swayPhase - 1.0f));

    const bool isMovingLeft = std::sin(phase) > 0.0f;
    if (isMovingLeft != std::signbit(m_Speed))
    {
        m_Speed = isMovingLeft ? -std::abs(m_Speed) : std::abs(m_Speed);
        UpdateFacingDirection();
    }

    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ m_FlightTop.x + offsetX, m_FlightTop.y + offsetY });
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::KoopaTroopa::LoseWings()
{
    m_KoopaTroopaState = KoopaTroopaState::Alive;

    m_ColliderCompPtr->SetIsMoveable(true);
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetCanSleep(true);
    m_ColliderCompPtr->ClearAllIgnoredColliders();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });

    m_SpriteRenderCompPtr->SetStartingFrame(0, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(2);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();

    FacePlayer();
}

void superMarioBros::KoopaTroopa::StartHopping()
{
    m_KoopaTroopaState = KoopaTroopaState::Hopping;

    m_ColliderCompPtr->SetAffectedByGravity(false);
    IgnoreBlocks();

    m_SpriteRenderCompPtr->SetStartingFrame(2, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(2);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();

    FacePlayer();
}

void superMarioBros::KoopaTroopa::UpdateHop() const
{
    if (m_Paused) return;

    sf::Vector2f velocity = m_ColliderCompPtr->GetVelocity();
    velocity.x = m_Speed;

    const float gravity = GameData::GetInstance().GetWorldData().gravity.y * m_KoopaData.hopGravityScale;
    if (velocity.y >= 0.0f && IsGroundBelow(0.0f))
        velocity.y = -std::sqrt(2.0f * gravity * m_KoopaData.hopHeight);
    else
        velocity.y = std::min(velocity.y + gravity * diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime(), m_KoopaData.hopMaxFallSpeed);

    m_ColliderCompPtr->SetVelocity(velocity);
}

void superMarioBros::KoopaTroopa::IgnoreBlocks() const
{
    const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject();
    if (world == nullptr) return;

    for (const diji::Transform* childTransform : world->GetRootComponent()->GetChildren())
    {
        const diji::Collider* collider = childTransform->GetGameObject()->GetComponent<diji::Collider>();
        if (collider == nullptr)
            continue;

        const std::string& tag = collider->GetTag();
        if (tag == "breakBlock" || tag == "luckyBlock" || tag == "HiddenBlock")
            m_ColliderCompPtr->IgnoreCollider(collider);
    }
}

void superMarioBros::KoopaTroopa::FacePlayer()
{
    if (m_PlayerTransformCompPtr == nullptr)
        return;

    const bool isPlayerOnLeft = m_PlayerTransformCompPtr->GetWorldPosition().x < m_TransformCompPtr->GetWorldPosition().x;
    if (isPlayerOnLeft == std::signbit(m_Speed))
        return;

    m_Speed = isPlayerOnLeft ? -std::abs(m_Speed) : std::abs(m_Speed);
    UpdateFacingDirection();
}

void superMarioBros::KoopaTroopa::HandleBumped()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);

    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
    SetShellAppearance();
    
    m_IsBumpHopping = false;
    m_ColliderCompPtr->SetIsMoveable(true);
    m_KoopaTroopaState = KoopaTroopaState::Bumped;
    m_ColliderCompPtr->SetStatic(false);

    for (const auto enemyCollider : GameManager::GetInstance().GetEnemyColliders())
    {
        if (enemyCollider == m_ColliderCompPtr) continue;
        m_ColliderCompPtr->OverlapCollider(enemyCollider);
    }
}

void superMarioBros::KoopaTroopa::SetRespawnTimer()
{
    m_TimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_SpriteRenderCompPtr->SetStartingFrame(m_ShellFrame, 0);
        m_SpriteRenderCompPtr->SetTotalAnimationFrames(m_ShellWakeFrameCount);
        m_SpriteRenderCompPtr->SetFrameDuration(0.135f);
        m_SpriteRenderCompPtr->SetLooping(true);
        m_SpriteRenderCompPtr->Play();
        m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
        m_SpriteRenderCompPtr->UpdateFrame();

        m_TimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [&]()
        {
            m_ColliderCompPtr->ClearOverlappedCollider(m_EnemyColliderCompPtr);
            m_ColliderCompPtr->SetIsMoveable(true);
            m_ColliderCompPtr->SetStatic(false);
            m_KoopaTroopaState = KoopaTroopaState::Alive;
            m_IsShellFlipped = false;
            m_IsBumpHopping = false;
                
            m_SpriteRenderCompPtr->SetStartingFrame(0, 0);
            m_SpriteRenderCompPtr->SetTotalAnimationFrames(2);
            m_SpriteRenderCompPtr->SetFrameDuration(0.15f);
            m_SpriteRenderCompPtr->SetLooping(true);
            m_SpriteRenderCompPtr->Play();
            m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
            m_SpriteRenderCompPtr->UpdateFrame();

            // can load direction here
            m_Speed = m_EnemyData.baseSpeed;
            UpdateFacingDirection();
            m_Paused = false;
        }, m_KoopaData.shellWakeUpDuration, false);
        
    }, m_KoopaData.shellWakeUpDelay, false);
}

void superMarioBros::KoopaTroopa::SetShellAppearance() const
{
    m_SpriteRenderCompPtr->SetStartingFrame(m_IsShellFlipped ? m_FlippedShellFrame : m_ShellFrame, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(0);
    m_SpriteRenderCompPtr->SetFrameDuration(0.1f);
    m_SpriteRenderCompPtr->SetLooping(false);
    m_SpriteRenderCompPtr->Pause();
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();
}

void superMarioBros::KoopaTroopa::HandleStomp()
{
    SetRespawnTimer();
    
    m_CurrentComboIndex = m_KoopaData.baseComboIndex;
    m_ColliderCompPtr->OverlapCollider(m_EnemyColliderCompPtr);
    m_ColliderCompPtr->SetIsMoveable(false);
    m_ColliderCompPtr->SetStatic(true);
    m_KoopaTroopaState = KoopaTroopaState::Stomped;
    
    SetShellAppearance();

    m_Speed = 0.0f;
}

void superMarioBros::KoopaTroopa::HandleStopBumpMovement()
{
    SetRespawnTimer();
    m_ColliderCompPtr->ClearAllOverlappedCollider();
    m_CurrentComboIndex = m_KoopaData.baseComboIndex;
    
    m_ColliderCompPtr->OverlapCollider(m_EnemyColliderCompPtr);
    m_ColliderCompPtr->SetIsMoveable(false);
    m_ColliderCompPtr->SetStatic(true);
    m_KoopaTroopaState = KoopaTroopaState::Stomped;
    m_Speed = 0.0f;
}

void superMarioBros::KoopaTroopa::LandBumpHop()
{
    m_IsBumpHopping = false;
    m_Speed = 0.0f;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    m_ColliderCompPtr->SetIsMoveable(false);
    m_ColliderCompPtr->SetStatic(true);
}

void superMarioBros::KoopaTroopa::UpdateFacingDirection() const
{
    m_SpriteRenderCompPtr->SetScale(std::signbit(m_Speed) ? -1.0f : 1.0f);
    m_SpriteRenderCompPtr->InvertSprite();
}

bool superMarioBros::KoopaTroopa::IsAtLedge() const
{
    if (m_IsTurningAtLedges == false || m_Paused || m_KoopaTroopaState != KoopaTroopaState::Alive)
        return false;

    const float frontOffset = m_ColliderCompPtr->GetAABB().size.x * 0.5f + m_KoopaData.ledgeLookAhead;
    return IsGroundBelow(0.0f) && IsGroundBelow(std::signbit(m_Speed) ? -frontOffset : frontOffset) == false;
}

bool superMarioBros::KoopaTroopa::IsGroundBelow(const float xOffset) const
{
    const sf::FloatRect aabb = m_ColliderCompPtr->GetAABB();
    const sf::Vector2f origin{ aabb.getCenter().x + xOffset, aabb.position.y + aabb.size.y - m_KoopaData.ledgeRayLength * 0.5f };
    constexpr sf::Vector2f dir = { 0.0f, 1.0f };

    const auto hit = diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(origin, dir, m_KoopaData.ledgeRayLength, m_ColliderCompPtr, true);
    return hit.has_value() && hit->info.hasCollision && GROUND_TAGS.contains(hit->collider->GetTag());
}
