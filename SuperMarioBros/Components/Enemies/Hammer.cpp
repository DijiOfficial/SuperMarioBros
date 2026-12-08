#include "Hammer.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../Player/PlayerCharacter.h"

#include <algorithm>

void superMarioBros::Hammer::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
    m_SpriteRenderCompPtr = GetOwner()->GetComponent<diji::SpriteRenderComponent>();
}

void superMarioBros::Hammer::Start()
{
    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
    {
        m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
        m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    }

    if (m_IsThrown == false)
        m_SpriteRenderCompPtr->Pause();
}

void superMarioBros::Hammer::FixedUpdate()
{
    if (m_IsThrown == false) return;
    if (m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->IsDeadOrPaused()) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_Velocity.y = std::min(m_Velocity.y + m_HammerBroData.hammerGravity * deltaTime, m_HammerBroData.hammerMaxFallSpeed);
    m_TransformCompPtr->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + m_Velocity * deltaTime);

    if (IsOffScreen())
    {
        Destroy();
        return;
    }

    if (m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->GetOwner()->IsActive())
        CheckPlayerHit();
}

void superMarioBros::Hammer::OnDestroy()
{
    OnDestroyedEvent.Broadcast();
}

void superMarioBros::Hammer::SetHeldPosition(const sf::Vector2f& position) const
{
    m_TransformCompPtr->SetWorldPosition(position);
}

void superMarioBros::Hammer::Throw(const bool isThrowingRight)
{
    m_IsThrown = true;
    m_Velocity = sf::Vector2f{ isThrowingRight ? m_HammerBroData.hammerSpeed.x : -m_HammerBroData.hammerSpeed.x, m_HammerBroData.hammerSpeed.y };
    m_SpriteRenderCompPtr->Play();
}

void superMarioBros::Hammer::CheckPlayerHit()
{
    const sf::FloatRect hammerArea{ m_TransformCompPtr->GetWorldPosition() + m_HammerBroData.hammerHitboxOffset - m_HammerBroData.hammerHitbox * 0.5f, m_HammerBroData.hammerHitbox };
    if (m_PlayerColliderCompPtr->GetAABB().findIntersection(hammerArea).has_value() == false)
    {
        m_HasHitPlayer = false;
        return;
    }

    if (m_HasHitPlayer) return;

    m_HasHitPlayer = true;
    m_Velocity.x = -m_Velocity.x;
    m_PlayerCharacterCompPtr->HitByHazard();
}

bool superMarioBros::Hammer::IsOffScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const sf::Vector2f halfSize = view.getSize() * 0.5f;
    const sf::Vector2f& position = m_TransformCompPtr->GetWorldPosition();
    const float margin = m_HammerBroData.hammerDespawnMargin;

    return position.x < view.getCenter().x - halfSize.x - margin
        || position.x > view.getCenter().x + halfSize.x + margin
        || position.y > view.getCenter().y + halfSize.y + margin;
}
