#include "CheepCheep.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <string>

superMarioBros::CheepCheep::CheepCheep(diji::GameObject* ownerPtr, const bool isRed)
    : BaseEnemy{ ownerPtr }
{
    m_Speed = -(isRed ? m_CheepCheepData.redSpeed : m_CheepCheepData.greySpeed);
}

void superMarioBros::CheepCheep::Start()
{
    BaseEnemy::Start();

    m_SpawnY = m_TransformCompPtr->GetWorldPosition().y;
    m_VerticalDirection = diji::RandNumber::GetRandomRangeInt(0, 1) == 0 ? -1.0f : 1.0f;
}

void superMarioBros::CheepCheep::Update()
{
    if (m_Paused) return;

    if (m_TransformCompPtr->GetWorldPosition().y > GameData::GetInstance().GetWorldData().waterKillPlaneY || IsPastLeftEdge())
        Destroy();
}

void superMarioBros::CheepCheep::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();

    if (m_IsDead)
    {
        m_FallSpeed = std::min(m_FallSpeed + m_CheepCheepData.deathGravity * deltaTime, m_CheepCheepData.deathMaxFallSpeed);
        position.y += m_FallSpeed * deltaTime;
    }
    else
    {
        position.x += m_Speed * deltaTime;
        position.y += m_VerticalDirection * m_CheepCheepData.bobSpeed * deltaTime;
        if ((position.y - m_SpawnY) * m_VerticalDirection > m_CheepCheepData.bobRange)
            m_VerticalDirection = -m_VerticalDirection;
    }

    m_TransformCompPtr->SetWorldPosition(position);
}

void superMarioBros::CheepCheep::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused || m_IsDead) return;
    if (other->GetTag() == "fireBall")
        return Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
}

void superMarioBros::CheepCheep::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::CheepCheep::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;
    m_IsDead = true;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);

    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);

    if (addPoints == false) return;
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_CheepCheepData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_CheepCheepData.points);
}

void superMarioBros::CheepCheep::OnDestroy()
{
    BaseEnemy::OnDestroy();

    if (m_SpawnCounter != nullptr)
        --*m_SpawnCounter;
}

bool superMarioBros::CheepCheep::IsPastLeftEdge() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float leftEdge = view.getCenter().x - view.getSize().x * 0.5f - static_cast<float>(m_CheepCheepData.frameSize.x);
    return m_TransformCompPtr->GetWorldPosition().x < leftEdge;
}
