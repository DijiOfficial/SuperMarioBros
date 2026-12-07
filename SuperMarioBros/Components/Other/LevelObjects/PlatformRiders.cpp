#include "PlatformRiders.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Singletons/GameData.h"

#include <algorithm>

void superMarioBros::PlatformRiders::Gather(const diji::Collider* platformCollider)
{
    const diji::PhysicsWorld* physicsWorld = diji::SceneManager::GetInstance().GetPhysicsWorld();
    const sf::FloatRect platformAABB = platformCollider->GetAABB();
    m_PlatformTop = diji::PhysicsWorld::Top(platformAABB);
    m_Tolerance = GameData::GetInstance().GetPlatformData().riderDetectionTolerance;

    const sf::FloatRect riderArea{ { platformAABB.position.x, m_PlatformTop - m_Tolerance - m_LastDropDistance }, { platformAABB.size.x, m_Tolerance * 2.0f + m_LastDropDistance } };
    physicsWorld->OverlapAABB(riderArea, m_Candidates, platformCollider);
    m_LastDropDistance = 0.0f;
}

const diji::Collider* superMarioBros::PlatformRiders::FindPlayer() const
{
    const auto it = std::ranges::find_if(m_Candidates, [this](const diji::Collider* rider)
    {
        return rider->GetTag() == "player" && diji::PhysicsWorld::Bottom(rider->GetAABB()) <= m_PlatformTop + m_Tolerance;
    });

    return it != m_Candidates.end() ? *it : nullptr;
}

void superMarioBros::PlatformRiders::Carry(const sf::Vector2f& delta)
{
    m_LastDropDistance = std::max(delta.y, 0.0f);

    for (const diji::Collider* rider : m_Candidates)
    {
        if (rider->IsStatic() || rider->IsMoveable() == false)
            continue;
        if (rider->GetCollisionResponse() != diji::Collider::CollisionResponse::Block)
            continue;
        if (diji::PhysicsWorld::Bottom(rider->GetAABB()) > m_PlatformTop + m_Tolerance)
            continue;

        const diji::GameObject* riderObject = rider->GetParent();
        diji::Collider* riderCollider = riderObject->GetComponent<diji::Collider>();
        sf::Vector2f riderDelta = delta;
        if (delta.y > 0.0f && rider->GetTag() == "player")
        {
            if (riderCollider->GetVelocity().y < 0.0f)
                continue;

            riderDelta.y = m_PlatformTop + delta.y - diji::PhysicsWorld::Bottom(rider->GetAABB());
            riderCollider->SetVelocity(sf::Vector2f{ riderCollider->GetVelocity().x, 0.0f });
        }

        riderObject->SetObjectPosition(riderObject->GetObjectPosition() + riderDelta);
        riderCollider->SyncTransform();
        rider->QueueWake();
    }
}
