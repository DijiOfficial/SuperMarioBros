#include "Spiny.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../Player/PlayerInformation.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <cmath>
#include <string>

superMarioBros::Spiny::Spiny(diji::GameObject* ownerPtr, const bool isEgg)
    : BaseEnemy{ ownerPtr }
    , m_IsEgg{ isEgg }
{
    if (m_IsEgg)
    {
        m_Speed = 0.0f;
        m_VerticalSpeed = -m_SpinyData.eggLaunchSpeed;
    }
}

void superMarioBros::Spiny::Start()
{
    BaseEnemy::Start();

    if (m_IsEgg)
    {
        SetAnimation(m_SpinyData.eggFrame);
        return;
    }

    SetAnimation(m_SpinyData.walkFrame);
    SetWalkDirection(m_Speed > 0.0f);
}

void superMarioBros::Spiny::FixedUpdate()
{
    if (m_Paused) return;

    if (m_IsEgg == false)
    {
        BaseEnemy::FixedUpdate();
        return;
    }

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_VerticalSpeed = std::min(m_VerticalSpeed + m_SpinyData.eggGravity * deltaTime, m_SpinyData.eggMaxFallSpeed);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, m_VerticalSpeed });
}

void superMarioBros::Spiny::OnDestroy()
{
    BaseEnemy::OnDestroy();

    if (m_SpawnCounter != nullptr)
        --*m_SpawnCounter;
}

void superMarioBros::Spiny::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo)
{
    if (m_Paused) return;
    if (other->GetTag() == "fireBall")
        return HandleBumpedBehavior(hitInfo.normal.x < 0.0f);

    if (m_IsEgg)
    {
        if (m_VerticalSpeed < 0.0f && hitInfo.normal.y >= 0.5f)
            m_VerticalSpeed = 0.0f;
        else if (m_VerticalSpeed > 0.0f && hitInfo.normal.y <= -0.5f && GROUND_TAGS.contains(other->GetTag()))
            Hatch();
        return;
    }

    if (diji::Helpers::isZero(hitInfo.normal.x))
        return;

    SetWalkDirection(hitInfo.normal.x > 0.0f);
}

void superMarioBros::Spiny::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    if (m_IsDead) return;
    m_IsDead = true;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);

    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();

    const sf::Vector2f impulse = isBumpingLeft ? sf::Vector2f{ -m_SpinyData.bumpImpulse.x, m_SpinyData.bumpImpulse.y } : m_SpinyData.bumpImpulse;
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->ApplyImpulse(impulse);
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
    m_Paused = true;

    if (addPoints == false) return;
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_SpinyData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_SpinyData.points);
}

void superMarioBros::Spiny::Kill(const bool isBumpingLeft, const bool addPoints)
{
    HandleBumpedBehavior(isBumpingLeft, addPoints);
}

void superMarioBros::Spiny::Hatch()
{
    m_IsEgg = false;
    m_VerticalSpeed = 0.0f;
    m_ColliderCompPtr->SetAffectedByGravity(true);
    SetAnimation(m_SpinyData.walkFrame);

    bool isWalkingRight = true;
    const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    if (player != nullptr && diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) >= m_SpinyData.walkRightChance)
        isWalkingRight = player->GetRootComponent()->GetWorldPosition().x > m_TransformCompPtr->GetWorldPosition().x;

    SetWalkDirection(isWalkingRight);
}

void superMarioBros::Spiny::SetWalkDirection(const bool isWalkingRight)
{
    const float speed = std::abs(m_EnemyData.baseSpeed);
    m_Speed = isWalkingRight ? speed : -speed;

    if (isWalkingRight)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::Spiny::SetAnimation(const int startingFrame) const
{
    m_SpriteRenderCompPtr->SetStartingFrame(startingFrame, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(m_SpinyData.frameCount);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();
}
