#include "CheepCheepSpawner.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "BulletBill.h"
#include "CheepCheep.h"
#include "FlyingCheepCheep.h"
#include "../Player/BroadcastPlayerPosition.h"
#include "../Player/PlayerCharacter.h"
#include "../../Helpers/WorldBuilder.h"

#include <cmath>

superMarioBros::CheepCheepSpawner::CheepCheepSpawner(diji::GameObject* ownerPtr, const bool isStopMarker, const EnemyFrenzy frenzy)
    : Component{ ownerPtr }
    , m_Frenzy{ frenzy }
    , m_IsStopMarker{ isStopMarker }
{
}

void superMarioBros::CheepCheepSpawner::Init()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
    m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    player->GetComponent<BroadcastPlayerPosition>()->OnPositionMileStoneReachedEvent.AddListener(this, &CheepCheepSpawner::CheckActivation);
}

void superMarioBros::CheepCheepSpawner::FixedUpdate()
{
    if (m_IsWaitingForPlayer && HasPlayerReachedMarker())
    {
        m_IsWaitingForPlayer = false;
        Activate();
    }

    if (m_IsSpawning == false)
        return;

    if (GameManager::GetInstance().GetActiveFrenzy() != m_Frenzy)
    {
        m_IsSpawning = false;
        Destroy();
        return;
    }

    if (m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    if (m_Frenzy == EnemyFrenzy::FlyingCheepCheep)
        UpdateFlyingSpawns(deltaTime);
    else if (m_Frenzy == EnemyFrenzy::BulletBill)
        UpdateBulletBillSpawns(deltaTime);
    else
        UpdateSwimmingSpawns(deltaTime);
}

void superMarioBros::CheepCheepSpawner::UpdateSwimmingSpawns(const float deltaTime)
{
    if (m_SpawnedCount >= m_CheepCheepData.maxSpawned)
    {
        m_SpawnTimer = PickSpawnInterval();
        return;
    }

    if (m_SpawnTimer > 0.0f)
    {
        m_SpawnTimer -= deltaTime;
        return;
    }

    SpawnCheepCheep();
    m_SpawnTimer = PickSpawnInterval();
}

void superMarioBros::CheepCheepSpawner::UpdateFlyingSpawns(const float deltaTime)
{
    if (m_SpawnTimer > 0.0f)
    {
        m_SpawnTimer -= deltaTime;
        return;
    }

    const int delayIndex = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_FlyingCheepCheepData.spawnDelays.size()) - 1);
    m_SpawnTimer = m_FlyingCheepCheepData.spawnDelays[static_cast<size_t>(delayIndex)];

    if (m_SpawnedCount >= m_FlyingCheepCheepData.maxSpawned)
        return;

    SpawnFlyingCheepCheep();
}

void superMarioBros::CheepCheepSpawner::UpdateBulletBillSpawns(const float deltaTime)
{
    if (m_SpawnTimer > 0.0f)
        m_SpawnTimer -= deltaTime;

    if (m_SpawnTimer > 0.0f || m_SpawnedCount >= m_BulletBillData.frenzyMaxBullets)
        return;

    SpawnBulletBill();
    m_SpawnTimer = m_BulletBillData.frenzySpawnDelay;
}

void superMarioBros::CheepCheepSpawner::CheckActivation(const int milestone)
{
    if (m_ActivationMilestone != milestone) return;

    if (HasPlayerReachedMarker() == false)
    {
        m_IsWaitingForPlayer = true;
        return;
    }

    Activate();
}

void superMarioBros::CheepCheepSpawner::Activate()
{
    GameManager& gameManager = GameManager::GetInstance();
    if (m_IsStopMarker)
    {
        gameManager.SetActiveFrenzy(EnemyFrenzy::None);
        Destroy();
        return;
    }

    m_IsSpawning = gameManager.GetActiveFrenzy() != m_Frenzy;
    gameManager.SetActiveFrenzy(m_Frenzy);
    if (m_IsSpawning == false)
        Destroy();
}

void superMarioBros::CheepCheepSpawner::SpawnCheepCheep()
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const sf::Vector2f position = { view.getCenter().x + view.getSize().x * 0.5f + m_CheepCheepData.spawnOffsetX, PickSpawnHeight(m_CheepCheepData.spawnHeights) };
    const bool isRed = diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) < m_CheepCheepData.spawnRedChance;

    auto cheepCheep = WorldBuilder::CreateCheepCheep(position, isRed);
    cheepCheep->GetComponent<CheepCheep>()->OnDestroyedEvent.AddListener(this, &CheepCheepSpawner::OnSpawnedEnemyDestroyed);
    ++m_SpawnedCount;

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("cheepCheep", std::move(cheepCheep), position);
    GameManager::GetInstance().AttachToWorldObject(object);
}

void superMarioBros::CheepCheepSpawner::SpawnFlyingCheepCheep()
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float playerX = m_PlayerColliderCompPtr->GetPosition().x;
    const int offsetIndex = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_FlyingCheepCheepData.spawnOffsetsX.size()) - 1);
    const float offsetX = m_FlyingCheepCheepData.spawnOffsetsX[static_cast<size_t>(offsetIndex)];
    const bool isRightOfPlayer = (offsetIndex & 2) != 0;
    const float spawnX = isRightOfPlayer ? playerX + offsetX : playerX - offsetX;
    const sf::Vector2f position = { spawnX, view.getCenter().y + view.getSize().y * 0.5f + m_FlyingCheepCheepData.spawnBelowScreen };

    auto cheepCheep = WorldBuilder::CreateFlyingCheepCheep(position, PickFlyingSpeed(spawnX, playerX));
    cheepCheep->GetComponent<FlyingCheepCheep>()->OnDestroyedEvent.AddListener(this, &CheepCheepSpawner::OnSpawnedEnemyDestroyed);
    ++m_SpawnedCount;

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("flyingCheepCheep", std::move(cheepCheep), position);
    GameManager::GetInstance().AttachToWorldObject(object);
}

void superMarioBros::CheepCheepSpawner::SpawnBulletBill()
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const sf::Vector2f position = { view.getCenter().x + view.getSize().x * 0.5f + m_BulletBillData.frenzySpawnOffsetX, PickSpawnHeight(m_BulletBillData.frenzyHeights) };

    BulletBill* bulletBill = WorldBuilder::SpawnBulletBill(position, -m_BulletBillData.speed);
    bulletBill->OnDestroyedEvent.AddListener(this, &CheepCheepSpawner::OnSpawnedEnemyDestroyed);
    ++m_SpawnedCount;
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BulletBillData.fireSound, false);
}

void superMarioBros::CheepCheepSpawner::OnSpawnedEnemyDestroyed()
{
    --m_SpawnedCount;
}

float superMarioBros::CheepCheepSpawner::PickFlyingSpeed(const float spawnX, const float playerX) const
{
    constexpr int SPEEDS_PER_GROUP = 4;
    const float playerSpeed = std::abs(m_PlayerColliderCompPtr->GetVelocity().x);
    const bool isPlayerStill = diji::Helpers::isZero(playerSpeed);

    int group = 2;
    if (isPlayerStill)
        group = 0;
    else if (playerSpeed < m_FlyingCheepCheepData.walkingSpeedThreshold)
        group = 1;

    const int speedIndex = group * SPEEDS_PER_GROUP + diji::RandNumber::GetRandomRangeInt(0, SPEEDS_PER_GROUP - 1);
    const float speed = m_FlyingCheepCheepData.horizontalSpeeds[static_cast<size_t>(speedIndex)];
    if (isPlayerStill && spawnX > playerX)
        return -speed;

    return speed;
}

bool superMarioBros::CheepCheepSpawner::HasPlayerReachedMarker() const
{
    return m_PlayerColliderCompPtr->GetPosition().x >= static_cast<float>(m_ActivationMilestone) * GameData::GetInstance().GetWorldData().tileSize;
}

float superMarioBros::CheepCheepSpawner::PickSpawnInterval() const
{
    return diji::RandNumber::GetRandomRangeFloat(m_CheepCheepData.spawnIntervalRange.x, m_CheepCheepData.spawnIntervalRange.y);
}

float superMarioBros::CheepCheepSpawner::PickSpawnHeight(const std::vector<float>& heights)
{
    const int heightCount = static_cast<int>(heights.size());
    const int allUsedMask = (1 << heightCount) - 1;
    if (m_UsedHeightsMask == allUsedMask)
        m_UsedHeightsMask = 0;

    int index = diji::RandNumber::GetRandomRangeInt(0, heightCount - 1);
    while ((m_UsedHeightsMask & (1 << index)) != 0)
        index = (index + 1) % heightCount;

    m_UsedHeightsMask |= 1 << index;
    return heights[static_cast<size_t>(index)];
}
