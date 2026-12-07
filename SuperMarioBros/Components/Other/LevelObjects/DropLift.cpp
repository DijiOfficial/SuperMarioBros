#include "DropLift.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../../Singletons/GameData.h"

#include <algorithm>

void superMarioBros::DropLift::Init()
{
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
}

void superMarioBros::DropLift::FixedUpdate()
{
    if (diji::SceneManager::GetInstance().GetPhysicsWorld()->IsPhysicsEnabled() == false) return;

    const GameData& gameData = GameData::GetInstance();
    const WorldData& worldData = gameData.GetWorldData();
    const float levelBottom = static_cast<float>(worldData.maxLevelHeight) * worldData.tileSize;
    if (diji::PhysicsWorld::Top(m_ColliderCompPtr->GetAABB()) > levelBottom)
        return;

    m_Riders.Gather(m_ColliderCompPtr);
    if (m_Riders.HasPlayer() == false)
        return;

    const PlatformData& platformData = gameData.GetPlatformData();
    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_Speed = std::min(m_Speed + platformData.dropAcceleration * deltaTime, platformData.dropMaxSpeed);

    const sf::Vector2f delta{ 0.0f, m_Speed * deltaTime };
    GetOwner()->SetObjectPosition(GetOwner()->GetObjectPosition() + delta);
    m_ColliderCompPtr->SyncTransform();
    m_Riders.Carry(delta);
}
