#include "BulletBill.h"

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

superMarioBros::BulletBill::BulletBill(diji::GameObject* ownerPtr, const float horizontalSpeed)
    : BaseEnemy{ ownerPtr }
{
    m_Speed = horizontalSpeed;
}

void superMarioBros::BulletBill::Start()
{
    BaseEnemy::Start();

    if (m_Speed > 0.0f)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::BulletBill::Update()
{
    if (m_Paused) return;

    if (IsOffScreen())
        Destroy();
}

void superMarioBros::BulletBill::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    if (m_IsDead)
        m_VerticalSpeed = std::min(m_VerticalSpeed + m_BulletBillData.gravity * deltaTime, m_BulletBillData.maxFallSpeed);

    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.x += m_Speed * deltaTime;
    position.y += m_VerticalSpeed * deltaTime;
    m_TransformCompPtr->SetWorldPosition(position);
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_Speed, m_VerticalSpeed });
}

void superMarioBros::BulletBill::OnDestroy()
{
    BaseEnemy::OnDestroy();

    if (m_IsCannonBullet)
        --m_CannonBulletCount;

    OnDestroyedEvent.Broadcast();
}

void superMarioBros::BulletBill::MarkAsCannonBullet()
{
    if (m_IsCannonBullet) return;

    m_IsCannonBullet = true;
    ++m_CannonBulletCount;
}

void superMarioBros::BulletBill::HandleStomp(const diji::Collider* other, const std::string& score)
{
    if (other != m_ColliderCompPtr || m_IsDead) return;

    StartFalling(false);
    SpawnPointsText(score);
}

void superMarioBros::BulletBill::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::BulletBill::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    StartFalling(true);

    if (addPoints == false) return;

    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_BulletBillData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_BulletBillData.points);
}

void superMarioBros::BulletBill::StartFalling(const bool isFlipped)
{
    m_IsDead = true;
    m_Speed = 0.0f;
    m_VerticalSpeed = 0.0f;
    if (isFlipped)
        m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));

    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
}

bool superMarioBros::BulletBill::IsOffScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    const sf::Vector2f halfSize = view.getSize() * 0.5f;

    const float aheadMargin = m_BulletBillData.despawnMargin;
    const float behindMargin = m_BulletBillData.despawnMargin + m_BulletBillData.frenzySpawnOffsetX;
    const bool isPastLeft = position.x < view.getCenter().x - halfSize.x - (m_Speed < 0.0f ? aheadMargin : behindMargin);
    const bool isPastRight = position.x > view.getCenter().x + halfSize.x + (m_Speed > 0.0f ? aheadMargin : behindMargin);
    const bool isPastSide = isPastLeft || isPastRight;
    const bool isBelowBottom = position.y > view.getCenter().y + halfSize.y + m_BulletBillData.despawnMargin;
    return isPastSide || isBelowBottom;
}
