#include "SwimmingEnemy.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <string>

superMarioBros::SwimmingEnemy::SwimmingEnemy(diji::GameObject* ownerPtr, const int points, const float despawnMargin)
    : BaseEnemy{ ownerPtr }
    , m_Points{ points }
    , m_DespawnMargin{ despawnMargin }
{
}

void superMarioBros::SwimmingEnemy::Update()
{
    if (m_Paused) return;

    if (m_TransformCompPtr->GetWorldPosition().y > GameData::GetInstance().GetWorldData().waterKillPlaneY || IsPastLeftEdge())
        Destroy();
}

void superMarioBros::SwimmingEnemy::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    if (m_IsDead == false)
    {
        Swim(deltaTime);
    }
    else
    {
        m_FallSpeed = std::min(m_FallSpeed + m_EnemyData.swimmingDeathGravity * deltaTime, m_EnemyData.swimmingDeathMaxFallSpeed);
        sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
        position.y += m_FallSpeed * deltaTime;
        m_TransformCompPtr->SetWorldPosition(position);
    }

    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::SwimmingEnemy::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused || m_IsDead) return;
    if (other->GetTag() == "fireBall")
        return Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
}

void superMarioBros::SwimmingEnemy::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::SwimmingEnemy::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;
    m_IsDead = true;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);

    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);

    if (addPoints == false) return;
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_Points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_Points);
}

bool superMarioBros::SwimmingEnemy::IsPastLeftEdge() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float leftEdge = view.getCenter().x - view.getSize().x * 0.5f - m_DespawnMargin;
    return m_TransformCompPtr->GetWorldPosition().x < leftEdge;
}
