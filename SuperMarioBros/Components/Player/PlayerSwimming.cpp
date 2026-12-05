#include "PlayerSwimming.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "PlayerCharacter.h"
#include "PlayerStates.h"
#include "../Other/LevelObjects/WaterCurrent.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <cmath>

superMarioBros::PlayerSwimming::PlayerSwimming(diji::GameObject* ownerPtr)
    : Component{ ownerPtr }
{
}

void superMarioBros::PlayerSwimming::Init()
{
    m_PlayerCharacterCompPtr = GetOwner()->GetComponent<PlayerCharacter>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_SpriteRenderCompPtr = GetOwner()->GetComponent<diji::SpriteRenderComponent>();
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

bool superMarioBros::PlayerSwimming::IsControlCutOff() const
{
    return m_IsSwimming && diji::PhysicsWorld::Bottom(m_ColliderCompPtr->GetAABB()) >= m_PlayerData.swim.controlCutoffY;
}

void superMarioBros::PlayerSwimming::UpdateSwimmingMode()
{
    const bool isInWater = GameManager::GetInstance().IsInWater();
    if (isInWater == m_IsSwimming) return;

    m_IsSwimming = isInWater;
    m_StrokeTimer = 0.0f;
    m_ArmTimer = 0.0f;
    m_KickTimer = 0.0f;
    m_ArmIndex = 0;
    m_IsKickFrame = false;
    m_IsStrokeHeld = false;
    m_HasPendingStroke = false;

    if (m_IsSwimming)
        return;

    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetMaxVelocity(m_PlayerData.baseMaxVelocity);
}

void superMarioBros::PlayerSwimming::Stroke()
{
    if (m_IsStrokeHeld) return;

    m_IsStrokeHeld = true;
    if (IsControlCutOff()) return;
    if (m_StrokeTimer <= 0.0f && m_ColliderCompPtr->GetVelocity().y < 0.0f) return;

    m_HasPendingStroke = true;
    m_StrokeTimer = m_PlayerData.swim.strokeDuration;
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_PlayerData.swim.strokeSound, false);
}

void superMarioBros::PlayerSwimming::HeadBump() const
{
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, m_PlayerData.swim.headBumpSpeed });
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_PlayerData.swim.headBumpSound, false);
}

void superMarioBros::PlayerSwimming::ApplySwimPhysics(const bool isOnGround)
{
    const SwimData& swimData = m_PlayerData.swim;
    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();

    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetMaxVelocity(sf::Vector2f{ isOnGround ? swimData.groundMaxSpeedX : swimData.maxSpeedX, m_PlayerData.baseMaxVelocity.y });

    const WaterCurrent* current = WaterCurrent::FindCurrentAt(m_TransformCompPtr->GetWorldPosition().x);
    const bool isInCurrent = current != nullptr;
    const bool isAboveSurface = diji::PhysicsWorld::Bottom(m_ColliderCompPtr->GetAABB()) < swimData.surfaceY;
    const bool isStrokingUp = m_HasPendingStroke && isAboveSurface == false;
    m_HasPendingStroke = false;

    sf::Vector2f velocity = m_ColliderCompPtr->GetVelocity();
    if (isStrokingUp)
    {
        velocity.y = -(isInCurrent ? swimData.currentStrokeSpeed : swimData.strokeSpeed);
    }
    else
    {
        float gravity = isInCurrent ? swimData.currentFallGravity : swimData.fallGravity;
        if (velocity.y < 0.0f)
        {
            const float riseGravity = isInCurrent ? swimData.currentRiseGravity : swimData.riseGravity;
            gravity = isAboveSurface ? swimData.surfaceGravity : riseGravity;
        }

        velocity.y = std::min(velocity.y + gravity * deltaTime, swimData.maxFallSpeed);
    }

    if (isInCurrent)
        velocity.y = std::min(velocity.y + swimData.currentDownForce * deltaTime, swimData.currentMaxFallSpeed);

    m_ColliderCompPtr->SetVelocity(velocity);

    if (isInCurrent)
        ApplyCurrentPull(current, deltaTime);

    if (m_StrokeTimer > 0.0f)
        m_StrokeTimer -= deltaTime;
}

void superMarioBros::PlayerSwimming::ApplyCurrentPull(const WaterCurrent* current, const float deltaTime) const
{
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    const float distanceToCenter = current->GetCenterX() - position.x;
    const float maxStep = m_PlayerData.swim.currentPullSpeed * deltaTime;
    position.x += std::clamp(distanceToCenter, -maxStep, maxStep);
    m_TransformCompPtr->SetWorldPosition(position);
    m_ColliderCompPtr->SyncTransform();
}

bool superMarioBros::PlayerSwimming::UpdateAnimation(const bool isOnGround)
{
    if (m_IsSwimming == false) return false;

    if (isOnGround)
    {
        m_ArmIndex = 0;
        m_ArmTimer = 0.0f;
        return false;
    }

    EnterSwimState();

    const float deltaTime = diji::TimeSingleton::GetInstance().GetDeltaTime();
    UpdateArms(deltaTime);
    UpdateKick(deltaTime);

    const int frame = m_ArmIndex * 2 + (m_IsKickFrame ? 1 : 0);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(frame);
    return true;
}

void superMarioBros::PlayerSwimming::EnterSwimState() const
{
    const PlayerStates::PlayerState currentState = m_PlayerCharacterCompPtr->GetCurrentState();
    if (m_PlayerCharacterCompPtr->IsSmallMario())
    {
        if (currentState != PlayerStates::PlayerState::Swim)
            m_PlayerCharacterCompPtr->ChangeState<SwimState>();
    }
    else if (currentState != PlayerStates::PlayerState::BigSwim)
    {
        if (m_PlayerCharacterCompPtr->IsFireMario())
            m_PlayerCharacterCompPtr->ChangeState<FireSwimState>();
        else
            m_PlayerCharacterCompPtr->ChangeState<BigSwimState>();
    }
}

void superMarioBros::PlayerSwimming::UpdateArms(const float deltaTime)
{
    const SwimData& swimData = m_PlayerData.swim;
    const bool isAnimating = m_StrokeTimer > 0.0f || m_IsStrokeHeld || m_ArmIndex != 0;
    if (isAnimating == false)
    {
        m_ArmTimer = 0.0f;
        return;
    }

    const bool isFast = std::abs(m_ColliderCompPtr->GetVelocity().x) >= swimData.armFastSpeedThreshold;
    const float frameTime = isFast ? swimData.armFastFrameTime : swimData.armSlowFrameTime;

    m_ArmTimer += deltaTime;
    if (m_ArmTimer < frameTime) return;

    m_ArmTimer -= frameTime;
    m_ArmIndex = (m_ArmIndex + 1) % ARM_POSITIONS;
}

void superMarioBros::PlayerSwimming::UpdateKick(const float deltaTime)
{
    m_KickTimer += deltaTime;
    if (m_KickTimer < m_PlayerData.swim.kickFrameTime) return;

    m_KickTimer -= m_PlayerData.swim.kickFrameTime;
    m_IsKickFrame = m_IsKickFrame == false;
}
