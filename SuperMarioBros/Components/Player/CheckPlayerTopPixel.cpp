#include "CheckPlayerTopPixel.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "PlayerCharacter.h"
#include "PlayerInputManager.h"
#include "PlayerSwimming.h"
#include "../../Interfaces/IPlayerBumpable.h"

void superMarioBros::CheckPlayerTopPixel::Init()
{
    m_PlayerInputManagerCompPtr = GetOwner()->GetComponent<PlayerInputManager>();
    m_PlayerSwimmingCompPtr = GetOwner()->GetComponent<PlayerSwimming>();
    m_PlayerCharacterCompPtr = GetOwner()->GetComponent<PlayerCharacter>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::CheckPlayerTopPixel::Update()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused() || m_PlayerInputManagerCompPtr->IsCollisionOffForAutoClimb())
    {
        m_WasRising = false;
        return;
    }

    const bool isRising = m_ColliderCompPtr->GetVelocity().y < 0.0f;
    const bool wasRising = m_WasRising;
    m_WasRising = isRising;

    if (isRising == false && wasRising == false)
        return;

    const bool isSwimming = m_PlayerSwimmingCompPtr->IsSwimming();
    const float standingOffset = m_PlayerCharacterCompPtr->IsSmallMario() ? 22.0f : 46.0f;
    const float offset = m_PlayerCharacterCompPtr->HasCrouchHitbox() ? -2.0f : standingOffset;
    const sf::Vector2f origin = m_TransformCompPtr->GetWorldPosition();
    constexpr sf::Vector2f dir = { 0, -1 };
    const sf::Vector2f top = { origin.x, origin.y - offset };

    if (const auto hit =  diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(top, dir, 4.0f, m_ColliderCompPtr))
    {
        if (hit->info.hasCollision == false) return;

        if (isSwimming)
        {
            if (hit->collider->GetCollisionResponse() == diji::Collider::CollisionResponse::Overlap) return;

            m_PlayerSwimmingCompPtr->HeadBump();
            m_WasRising = false;
            return;
        }

        const auto playerBumpableInterface = diji::InterfaceRegistry::GetInterface<IPlayerBumpable>(hit->collider->GetParent());
        if (hit->collider->GetCollisionResponse() == diji::Collider::CollisionResponse::Overlap && playerBumpableInterface == nullptr) return;

        m_PlayerInputManagerCompPtr->Bump();
        m_WasRising = false;

        if (playerBumpableInterface == nullptr) return;

        playerBumpableInterface->Bump();
    }
}
