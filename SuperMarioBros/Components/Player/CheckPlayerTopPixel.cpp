#include "CheckPlayerTopPixel.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "PlayerCharacter.h"
#include "PlayerInputManager.h"
#include "PlayerSwimming.h"
#include "../../Interfaces/IPlayerBumpable.h"

#include <vector>

void superMarioBros::CheckPlayerTopPixel::Init()
{
    m_PlayerInputManagerCompPtr = GetOwner()->GetComponent<PlayerInputManager>();
    m_PlayerSwimmingCompPtr = GetOwner()->GetComponent<PlayerSwimming>();
    m_PlayerCharacterCompPtr = GetOwner()->GetComponent<PlayerCharacter>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::CheckPlayerTopPixel::HandleHeadHit(const diji::Collider* other)
{
    if (m_PlayerSwimmingCompPtr->IsSwimming())
    {
        if (other->GetCollisionResponse() == diji::Collider::CollisionResponse::Overlap) return;

        m_PlayerSwimmingCompPtr->HeadBump();
        m_WasRising = false;
        m_JumpStartChecksLeft = 0;
        return;
    }

    const auto playerBumpableInterface = diji::InterfaceRegistry::GetInterface<IPlayerBumpable>(other->GetParent());
    if (other->GetCollisionResponse() == diji::Collider::CollisionResponse::Overlap && playerBumpableInterface == nullptr) return;

    m_PlayerInputManagerCompPtr->Bump();
    m_WasRising = false;
    m_JumpStartChecksLeft = 0;

    if (playerBumpableInterface == nullptr) return;

    playerBumpableInterface->Bump();
}

const diji::Collider* superMarioBros::CheckPlayerTopPixel::FindBlockAboveHead(const sf::FloatRect& aabb) const
{
    const PlayerData& playerData = GameData::GetInstance().GetPlayerData();
    const sf::Vector2f center = aabb.getCenter();
    const float probeWidth = playerData.jumpStartHeadProbeWidth;
    const float reach = playerData.jumpStartHeadReach;
    const sf::FloatRect probe{ sf::Vector2f{ center.x - probeWidth * 0.5f, aabb.position.y - reach }, sf::Vector2f{ probeWidth, center.y - aabb.position.y + reach } };

    std::vector<const diji::Collider*> hits;
    diji::SceneManager::GetInstance().GetPhysicsWorld()->OverlapAABB(probe, hits, m_ColliderCompPtr);

    const diji::Collider* closest = nullptr;
    float closestBottom = 0.0f;
    for (const diji::Collider* hit : hits)
    {
        if (hit->GetCollisionResponse() != diji::Collider::CollisionResponse::Block) continue;

        const float bottom = diji::PhysicsWorld::Bottom(hit->GetAABB());
        if (bottom > center.y) continue;

        if (closest == nullptr || bottom > closestBottom)
        {
            closest = hit;
            closestBottom = bottom;
        }
    }

    return closest;
}

void superMarioBros::CheckPlayerTopPixel::Update()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused() || m_PlayerInputManagerCompPtr->IsCollisionOffForAutoClimb())
    {
        m_WasRising = false;
        m_WasJumping = false;
        m_JumpStartChecksLeft = 0;
        return;
    }

    const bool isRising = m_ColliderCompPtr->GetVelocity().y < 0.0f;
    const bool wasRising = m_WasRising;
    m_WasRising = isRising;

    const bool isJumping = m_PlayerInputManagerCompPtr->IsJumping();
    if (isJumping && m_WasJumping == false)
        m_JumpStartChecksLeft = GameData::GetInstance().GetPlayerData().jumpStartHeadCheckFrames;
    m_WasJumping = isJumping;

    const bool isJumpStarting = m_JumpStartChecksLeft > 0;
    if (isJumpStarting)
        --m_JumpStartChecksLeft;

    if (isRising == false && wasRising == false && isJumpStarting == false)
        return;

    const sf::FloatRect aabb = m_ColliderCompPtr->GetAABB();
    constexpr sf::Vector2f dir = { 0, -1 };
    const sf::Vector2f top = { aabb.getCenter().x, aabb.position.y + GameData::GetInstance().GetPlayerData().headRayInset };

    if (const auto hit = diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(top, dir, 4.0f, m_ColliderCompPtr))
    {
        if (hit->info.hasCollision)
            HandleHeadHit(hit->collider);
        return;
    }

    if (isJumpStarting)
    {
        if (const diji::Collider* blockAbove = FindBlockAboveHead(aabb))
            HandleHeadHit(blockAbove);
    }
}
