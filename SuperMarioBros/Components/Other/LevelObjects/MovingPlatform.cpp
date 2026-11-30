#include "MovingPlatform.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../../Singletons/GameData.h"

#include <algorithm>

superMarioBros::MovingPlatform::MovingPlatform(diji::GameObject* ownerPtr, const diji::Directions direction, const int range)
    : Component{ ownerPtr }
    , m_MoveDirection{ diji::Helpers::DirectionToVector<float>(direction) }
    , m_Range{ range }
{
}

void superMarioBros::MovingPlatform::Init()
{
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
}

void superMarioBros::MovingPlatform::FixedUpdate()
{
    const diji::PhysicsWorld* physicsWorld = diji::SceneManager::GetInstance().GetPhysicsWorld();
    if (physicsWorld->IsPhysicsEnabled() == false)
        return;

    const PlatformData& platformData = GameData::GetInstance().GetPlatformData();
    const sf::Vector2f delta = ComputeMoveDelta();

    const sf::FloatRect platformAABB = m_ColliderCompPtr->GetAABB();
    const float platformTop = diji::PhysicsWorld::Top(platformAABB);
    const float tolerance = platformData.riderDetectionTolerance;
    const sf::FloatRect riderArea{ { platformAABB.position.x, platformTop - tolerance }, { platformAABB.size.x, tolerance * 2.0f } };
    physicsWorld->OverlapAABB(riderArea, m_RiderCandidates, m_ColliderCompPtr);

    sf::Vector2f newPosition = GetOwner()->GetObjectPosition() + delta;
    const bool hasWrapped = m_Range == 0 && TryWrapAroundLevel(newPosition);
    GetOwner()->SetObjectPosition(newPosition);
    m_ColliderCompPtr->SyncTransform();

    if (hasWrapped)
        return;

    for (const diji::Collider* rider : m_RiderCandidates)
    {
        if (rider->IsStatic() || rider->IsMoveable() == false)
            continue;
        if (rider->GetCollisionResponse() != diji::Collider::CollisionResponse::Block)
            continue;
        if (diji::PhysicsWorld::Bottom(rider->GetAABB()) > platformTop + tolerance)
            continue;

        const diji::GameObject* riderObject = rider->GetParent();
        riderObject->SetObjectPosition(riderObject->GetObjectPosition() + delta);
        riderObject->GetComponent<diji::Collider>()->SyncTransform();
        rider->QueueWake();
    }
}

sf::Vector2f superMarioBros::MovingPlatform::ComputeMoveDelta()
{
    const sf::Vector2f direction = m_IsReturning ? -m_MoveDirection : m_MoveDirection;
    const float step = GameData::GetInstance().GetPlatformData().speed * diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();

    if (m_Range == 0)
        return direction * step;

    const float maxDistance = static_cast<float>(m_Range) * GameData::GetInstance().GetWorldData().tileSize;
    const float distance = std::min(step, maxDistance - m_TravelledDistance);
    m_TravelledDistance += distance;

    if (m_TravelledDistance >= maxDistance)
    {
        m_TravelledDistance = 0.0f;
        m_IsReturning = m_IsReturning == false;
    }

    return direction * distance;
}

bool superMarioBros::MovingPlatform::TryWrapAroundLevel(sf::Vector2f& position) const
{
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    const float halfHeight = GameData::GetInstance().GetPlatformData().height * 0.5f;
    const float levelBottom = static_cast<float>(worldData.maxLevelHeight) * worldData.tileSize;

    if (m_MoveDirection.y < 0.0f && position.y + halfHeight < 0.0f)
    {
        position.y = levelBottom + halfHeight;
        return true;
    }

    if (m_MoveDirection.y > 0.0f && position.y - halfHeight > levelBottom)
    {
        position.y = -halfHeight;
        return true;
    }

    return false;
}
