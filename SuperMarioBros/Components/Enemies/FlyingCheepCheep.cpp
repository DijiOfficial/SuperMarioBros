#include "FlyingCheepCheep.h"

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

superMarioBros::FlyingCheepCheep::FlyingCheepCheep(diji::GameObject* ownerPtr, const float horizontalSpeed)
    : BaseEnemy{ ownerPtr }
{
    m_Speed = horizontalSpeed;
    m_VerticalSpeed = -m_FlyingCheepCheepData.launchSpeed;
}

void superMarioBros::FlyingCheepCheep::Start()
{
    BaseEnemy::Start();

    if (m_Speed > 0.0f)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::FlyingCheepCheep::Update()
{
    if (m_Paused) return;

    if (m_VerticalSpeed > 0.0f && IsBelowScreen())
        Destroy();
}

void superMarioBros::FlyingCheepCheep::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_VerticalSpeed = std::min(m_VerticalSpeed + m_FlyingCheepCheepData.gravity * deltaTime, m_FlyingCheepCheepData.maxFallSpeed);

    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.x += m_Speed * deltaTime;
    position.y += m_VerticalSpeed * deltaTime;
    m_TransformCompPtr->SetWorldPosition(position);
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_Speed, m_VerticalSpeed });
}

void superMarioBros::FlyingCheepCheep::OnDestroy()
{
    BaseEnemy::OnDestroy();

    if (m_SpawnCounter != nullptr)
        --*m_SpawnCounter;
}

void superMarioBros::FlyingCheepCheep::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused || m_IsDead) return;

    if (other->GetTag() == "fireBall")
        Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
}

void superMarioBros::FlyingCheepCheep::HandleStomp(const diji::Collider* other, const std::string& score)
{
    if (other != m_ColliderCompPtr || m_IsDead) return;

    Kill();
    SpawnPointsText(score);
}

void superMarioBros::FlyingCheepCheep::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::FlyingCheepCheep::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    Kill();

    if (addPoints == false) return;

    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_FlyingCheepCheepData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_FlyingCheepCheepData.points);
}

void superMarioBros::FlyingCheepCheep::Kill()
{
    m_IsDead = true;
    m_Speed = 0.0f;
    m_VerticalSpeed = std::max(m_VerticalSpeed, 0.0f);
    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
}

bool superMarioBros::FlyingCheepCheep::IsBelowScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float bottomEdge = view.getCenter().y + view.getSize().y * 0.5f + m_FlyingCheepCheepData.despawnMargin;
    return m_TransformCompPtr->GetWorldPosition().y > bottomEdge;
}
