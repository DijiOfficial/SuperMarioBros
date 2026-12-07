#include "BalanceLift.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../../Singletons/GameData.h"
#include "../../../Singletons/GameManager.h"

#include <algorithm>
#include <cmath>
#include <string>

void superMarioBros::BalanceLift::Init()
{
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
}

void superMarioBros::BalanceLift::OnDestroy()
{
    if (m_RopePtr != nullptr)
        m_RopePtr->Destroy();

    if (m_PartnerPtr != nullptr)
    {
        m_PartnerPtr->m_PartnerPtr = nullptr;
        m_PartnerPtr->m_IsLeader = false;
        m_PartnerPtr = nullptr;
    }
}

void superMarioBros::BalanceLift::SetRope(const diji::GameObject* rope)
{
    m_RopePtr = rope;
    m_RopeSpriteCompPtr = rope->GetComponent<diji::SpriteRenderComponent>();
    UpdateRope();
}

void superMarioBros::BalanceLift::LinkPartner(BalanceLift* partner)
{
    m_PartnerPtr = partner;
    m_IsLeader = true;
    partner->m_PartnerPtr = this;
    partner->m_IsLeader = false;
}

void superMarioBros::BalanceLift::FixedUpdate()
{
    if (m_IsLeader == false || m_PartnerPtr == nullptr || diji::SceneManager::GetInstance().GetPhysicsWorld()->IsPhysicsEnabled() == false) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_Riders.Gather(m_ColliderCompPtr);
    m_PartnerPtr->m_Riders.Gather(m_PartnerPtr->m_ColliderCompPtr);

    if (m_IsFalling)
    {
        UpdateFall(deltaTime);
        return;
    }

    UpdateBalance(deltaTime);
}

void superMarioBros::BalanceLift::UpdateBalance(const float deltaTime)
{
    const PlatformData& platformData = GameData::GetInstance().GetPlatformData();
    const diji::Collider* playerOnThis = m_Riders.FindPlayer();
    const diji::Collider* playerOnPartner = m_PartnerPtr->m_Riders.FindPlayer();
    const float acceleration = platformData.balanceAcceleration * deltaTime;

    if (playerOnThis != nullptr)
        m_Speed += acceleration;
    else if (playerOnPartner != nullptr)
        m_Speed -= acceleration;
    else if (std::abs(m_Speed) <= acceleration)
        m_Speed = 0.0f;
    else
        m_Speed -= std::copysign(acceleration, m_Speed);

    m_Speed = std::clamp(m_Speed, -platformData.balanceMaxSpeed, platformData.balanceMaxSpeed);
    float deltaY = m_Speed * deltaTime;

    if (GetTop() + deltaY < platformData.balanceTopLimit)
    {
        if (playerOnPartner != nullptr)
        {
            BreakRope(playerOnPartner);
            return;
        }

        deltaY = platformData.balanceTopLimit - GetTop();
        m_Speed = 0.0f;
    }

    if (m_PartnerPtr->GetTop() - deltaY < platformData.balanceTopLimit)
    {
        if (playerOnThis != nullptr)
        {
            BreakRope(playerOnThis);
            return;
        }

        deltaY = m_PartnerPtr->GetTop() - platformData.balanceTopLimit;
        m_Speed = 0.0f;
    }

    if (diji::Helpers::isZero(deltaY))
        return;

    Move(deltaY);
    m_PartnerPtr->Move(-deltaY);
}

void superMarioBros::BalanceLift::UpdateFall(const float deltaTime)
{
    const GameData& gameData = GameData::GetInstance();
    const WorldData& worldData = gameData.GetWorldData();
    const float levelBottom = static_cast<float>(worldData.maxLevelHeight) * worldData.tileSize;
    if (GetTop() > levelBottom && m_PartnerPtr->GetTop() > levelBottom)
        return;

    const PlatformData& platformData = gameData.GetPlatformData();
    m_Speed = std::min(m_Speed + platformData.balanceFallAcceleration * deltaTime, platformData.balanceMaxSpeed);

    const float deltaY = m_Speed * deltaTime;
    Move(deltaY);
    m_PartnerPtr->Move(deltaY);
}

void superMarioBros::BalanceLift::BreakRope(const diji::Collider* player)
{
    const int points = GameData::GetInstance().GetPlatformData().balanceBreakPoints;

    m_IsFalling = true;
    m_Speed = 0.0f;
    m_RopeSpriteCompPtr->DisableRender();
    m_PartnerPtr->m_RopeSpriteCompPtr->DisableRender();

    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(points);
    GameManager::SpawnPointsText(player->GetPosition(), std::to_string(points));
}

void superMarioBros::BalanceLift::Move(const float deltaY)
{
    const sf::Vector2f delta{ 0.0f, deltaY };
    GetOwner()->SetObjectPosition(GetOwner()->GetObjectPosition() + delta);
    m_ColliderCompPtr->SyncTransform();
    m_Riders.Carry(delta);
    UpdateRope();
}

void superMarioBros::BalanceLift::UpdateRope() const
{
    const float ropeTop = GameData::GetInstance().GetPlatformData().balanceRopeTop;
    const int length = std::max(static_cast<int>(std::round(GetTop() - ropeTop)), 0);

    m_RopeSpriteCompPtr->SetFrameSizeY(length);
    m_RopeSpriteCompPtr->UpdateFrame();
    m_RopePtr->SetObjectPosition(sf::Vector2f{ m_RopePtr->GetObjectPosition().x, ropeTop + static_cast<float>(length) * 0.5f });
}

float superMarioBros::BalanceLift::GetTop() const
{
    return diji::PhysicsWorld::Top(m_ColliderCompPtr->GetAABB());
}
