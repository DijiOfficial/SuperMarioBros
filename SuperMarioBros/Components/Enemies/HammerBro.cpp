#include "HammerBro.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "Hammer.h"
#include "../Player/PlayerInformation.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <string>
#include <vector>

void superMarioBros::HammerBro::Start()
{
    BaseEnemy::Start();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayerTransformCompPtr = player->GetRootComponent();

    m_JumpTimer = PickJumpInterval();
    UpdateFacing(true);
}

void superMarioBros::HammerBro::Update()
{
    if (m_TransformCompPtr->GetWorldPosition().y > 600.f)
        DropHeldHammer();

    BaseEnemy::Update();
}

void superMarioBros::HammerBro::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();

    if (m_IsDead)
    {
        m_VerticalSpeed = std::min(m_VerticalSpeed + m_HammerBroData.gravity * deltaTime, m_HammerBroData.maxFallSpeed);
        position.y += m_VerticalSpeed * deltaTime;
        m_TransformCompPtr->SetWorldPosition(position);
        m_ColliderCompPtr->SyncTransform();
        return;
    }

    UpdateFacing();
    UpdateHorizontalSpeed(deltaTime);
    position.x += m_Speed * deltaTime;
    UpdateVerticalMovement(deltaTime, position);

    m_TransformCompPtr->SetWorldPosition(position);
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_Speed, m_VerticalSpeed });

    UpdateThrowing(deltaTime);
}

void superMarioBros::HammerBro::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused || m_IsDead) return;

    if (other->GetTag() == "fireBall")
        Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
}

void superMarioBros::HammerBro::HandleStomp(const diji::Collider* other, const std::string& score)
{
    if (other != m_ColliderCompPtr || m_IsDead) return;

    Kill(0.0f);
    SpawnPointsText(score);
}

void superMarioBros::HammerBro::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::HammerBro::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    Kill(-m_HammerBroData.deathBumpSpeed);

    if (addPoints == false) return;

    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_HammerBroData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_HammerBroData.points);
}

void superMarioBros::HammerBro::UpdateFacing(const bool forceUpdate)
{
    if (m_PlayerTransformCompPtr == nullptr) return;

    const bool isPlayerRight = m_PlayerTransformCompPtr->GetWorldPosition().x > m_TransformCompPtr->GetWorldPosition().x;
    if (isPlayerRight == m_IsFacingRight && forceUpdate == false) return;

    m_IsFacingRight = isPlayerRight;
    if (m_IsFacingRight)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::HammerBro::UpdateHorizontalSpeed(const float deltaTime)
{
    m_ChaseTimer = std::max(m_ChaseTimer - deltaTime, 0.0f);
    if (m_ChaseTimer <= 0.0f && m_IsFacingRight == false)
    {
        m_Speed = -m_HammerBroData.chaseSpeed;
        return;
    }

    m_ShimmyTimer -= deltaTime;
    if (m_ShimmyTimer <= 0.0f)
    {
        m_ShimmyTimer += m_HammerBroData.shimmyTime;
        m_ShimmyDirection = -m_ShimmyDirection;
    }

    m_Speed = m_ShimmyDirection * m_HammerBroData.shimmySpeed;
}

void superMarioBros::HammerBro::UpdateVerticalMovement(const float deltaTime, sf::Vector2f& position)
{
    if (m_IsGrounded)
    {
        m_JumpTimer -= deltaTime;
        if (m_JumpTimer <= 0.0f)
            Jump();
        else if (FindLandingTop(GetFeetY() - 1.0f, GetFeetY() + 1.0f).has_value() == false)
            m_IsGrounded = false;

        if (m_IsGrounded)
            return;
    }

    m_IgnoreLandingTimer = std::max(m_IgnoreLandingTimer - deltaTime, 0.0f);
    m_VerticalSpeed = std::min(m_VerticalSpeed + m_HammerBroData.gravity * deltaTime, m_HammerBroData.maxFallSpeed);

    const float step = m_VerticalSpeed * deltaTime;
    position.y += step;

    if (m_VerticalSpeed <= 0.0f || m_IgnoreLandingTimer > 0.0f) return;

    const float previousFeetY = GetFeetY();
    const float feetY = previousFeetY + step;
    const std::optional<float> landingTop = FindLandingTop(previousFeetY, feetY);
    if (landingTop.has_value() == false) return;

    position.y -= feetY - landingTop.value();
    m_VerticalSpeed = 0.0f;
    m_IsGrounded = true;
    m_JumpTimer = PickJumpInterval();
}

void superMarioBros::HammerBro::UpdateThrowing(const float deltaTime)
{
    if (m_HeldHammerPtr != nullptr)
    {
        m_HoldTimer -= deltaTime;
        if (m_HoldTimer <= 0.0f)
            ReleaseHammer();
        else
            m_HeldHammerPtr->SetHeldPosition(m_TransformCompPtr->GetWorldPosition() + m_HammerBroData.hammerHoldOffset);
        return;
    }

    m_ThrowTimer -= deltaTime;
    if (m_ThrowTimer > 0.0f) return;

    m_ThrowTimer += m_HammerBroData.throwInterval;
    if (IsOnScreen() && diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) < m_HammerBroData.throwChance)
        StartHolding();
}

void superMarioBros::HammerBro::Jump()
{
    const float feetY = GetFeetY();

    bool isHighJump = diji::RandNumber::GetRandomRangeInt(0, 1) == 0;
    if (feetY >= m_HammerBroData.highJumpMinFeetY)
        isHighJump = true;
    else if (feetY < m_HammerBroData.lowJumpMaxFeetY)
        isHighJump = false;

    m_VerticalSpeed = isHighJump ? -m_HammerBroData.highJumpSpeed : -m_HammerBroData.lowJumpSpeed;
    m_IgnoreLandingTimer = m_HammerBroData.ignoreLandingTime;
    m_IsGrounded = false;
}

void superMarioBros::HammerBro::StartHolding()
{
    m_HeldHammerPtr = WorldBuilder::SpawnHammer(m_TransformCompPtr->GetWorldPosition() + m_HammerBroData.hammerHoldOffset);
    m_HeldHammerPtr->SetHeldPosition(m_TransformCompPtr->GetWorldPosition() + m_HammerBroData.hammerHoldOffset);
    m_HoldTimer = m_HammerBroData.holdTime;
    SetThrowPose(true);
}

void superMarioBros::HammerBro::ReleaseHammer()
{
    m_HeldHammerPtr->Throw(m_IsFacingRight);
    m_HeldHammerPtr = nullptr;
    SetThrowPose(false);
}

void superMarioBros::HammerBro::DropHeldHammer()
{
    if (m_HeldHammerPtr == nullptr) return;

    m_HeldHammerPtr->Destroy();
    m_HeldHammerPtr = nullptr;
}

void superMarioBros::HammerBro::SetThrowPose(const bool isThrowing) const
{
    m_SpriteRenderCompPtr->SetStartingFrame(isThrowing ? m_HammerBroData.throwFrame : 0, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(m_HammerBroData.walkFrameCount);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();
}

void superMarioBros::HammerBro::Kill(const float verticalSpeed)
{
    m_IsDead = true;
    DropHeldHammer();
    m_Speed = 0.0f;
    m_VerticalSpeed = verticalSpeed;
    m_IsGrounded = false;
    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
}

std::optional<float> superMarioBros::HammerBro::FindLandingTop(const float previousFeetY, const float feetY) const
{
    const sf::FloatRect aabb = m_ColliderCompPtr->GetAABB();
    const sf::FloatRect area{ sf::Vector2f{ aabb.position.x, previousFeetY }, sf::Vector2f{ aabb.size.x, feetY - previousFeetY + 1.0f } };

    std::vector<const diji::Collider*> hits;
    diji::SceneManager::GetInstance().GetPhysicsWorld()->OverlapAABB(area, hits, m_ColliderCompPtr);

    std::optional<float> landingTop;
    for (const diji::Collider* hit : hits)
    {
        if (hit->GetCollisionResponse() != diji::Collider::CollisionResponse::Block) continue;
        if (GROUND_TAGS.contains(hit->GetTag()) == false) continue;

        const float top = diji::PhysicsWorld::Top(hit->GetAABB());
        if (top < previousFeetY - 0.01f || top > feetY) continue;

        if (landingTop.has_value() == false || top < landingTop.value())
            landingTop = top;
    }

    return landingTop;
}

float superMarioBros::HammerBro::GetFeetY() const
{
    return diji::PhysicsWorld::Bottom(m_ColliderCompPtr->GetAABB());
}

float superMarioBros::HammerBro::PickJumpInterval() const
{
    return diji::RandNumber::GetRandomRangeFloat(m_HammerBroData.jumpIntervalRange.x, m_HammerBroData.jumpIntervalRange.y);
}

bool superMarioBros::HammerBro::IsOnScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float halfWidth = view.getSize().x * 0.5f;
    const float x = m_TransformCompPtr->GetWorldPosition().x;
    return x > view.getCenter().x - halfWidth && x < view.getCenter().x + halfWidth;
}
