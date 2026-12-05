#include "BowserFire.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../Player/PlayerCharacter.h"

#include <algorithm>

void superMarioBros::BowserFire::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::BowserFire::Start()
{
    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
    {
        m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
        m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    }
}

void superMarioBros::BowserFire::FixedUpdate()
{
    if (m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.x -= m_BowserData.fireSpeed * deltaTime;

    const float maxStep = m_BowserData.fireVerticalSpeed * deltaTime;
    position.y += std::clamp(m_TargetY - position.y, -maxStep, maxStep);
    m_TransformCompPtr->SetWorldPosition(position);

    if (IsPastLeftEdge())
    {
        Destroy();
        return;
    }

    if (m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->GetOwner()->IsActive())
        CheckPlayerHit();
}

void superMarioBros::BowserFire::CheckPlayerHit() const
{
    const sf::FloatRect fireArea{ m_TransformCompPtr->GetWorldPosition() + m_BowserData.fireHitboxOffset - m_BowserData.fireHitbox * 0.5f, m_BowserData.fireHitbox };
    if (m_PlayerColliderCompPtr->GetAABB().findIntersection(fireArea).has_value() == false)
        return;

    m_PlayerCharacterCompPtr->HitByHazard();
}

bool superMarioBros::BowserFire::IsPastLeftEdge() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float leftEdge = view.getCenter().x - view.getSize().x * 0.5f - static_cast<float>(m_BowserData.fireFrameSize.x);
    return m_TransformCompPtr->GetWorldPosition().x < leftEdge;
}
