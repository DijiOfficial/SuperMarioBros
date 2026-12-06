#include "CheepCheepSpawner.h"

#include "Engine/Components/Camera.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "CheepCheep.h"
#include "../Player/BroadcastPlayerPosition.h"
#include "../Player/PlayerCharacter.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameManager.h"

void superMarioBros::CheepCheepSpawner::Init()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
    player->GetComponent<BroadcastPlayerPosition>()->OnPositionMileStoneReachedEvent.AddListener(this, &CheepCheepSpawner::CheckActivation);
}

void superMarioBros::CheepCheepSpawner::FixedUpdate()
{
    if (m_IsSpawning == false) return;

    if (GameManager::GetInstance().IsCheepCheepFrenzyActive() == false)
    {
        m_IsSpawning = false;
        Destroy();
        return;
    }

    if (m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    if (*m_SpawnedCount >= m_CheepCheepData.maxSpawned)
    {
        m_SpawnTimer = PickSpawnInterval();
        return;
    }

    if (m_SpawnTimer > 0.0f)
    {
        m_SpawnTimer -= diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
        return;
    }

    SpawnCheepCheep();
    m_SpawnTimer = PickSpawnInterval();
}

void superMarioBros::CheepCheepSpawner::CheckActivation(const int milestone)
{
    if (m_ActivationMilestone != milestone) return;

    GameManager& gameManager = GameManager::GetInstance();
    if (m_IsStopMarker)
    {
        gameManager.SetCheepCheepFrenzyActive(false);
        Destroy();
        return;
    }

    m_IsSpawning = gameManager.IsCheepCheepFrenzyActive() == false;
    gameManager.SetCheepCheepFrenzyActive(true);
    if (m_IsSpawning == false)
        Destroy();
}

void superMarioBros::CheepCheepSpawner::SpawnCheepCheep()
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const sf::Vector2f position = { view.getCenter().x + view.getSize().x * 0.5f + m_CheepCheepData.spawnOffsetX, PickSpawnHeight() };
    const bool isRed = diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) < m_CheepCheepData.spawnRedChance;

    auto cheepCheep = WorldBuilder::CreateCheepCheep(position, isRed);
    cheepCheep->GetComponent<CheepCheep>()->SetSpawnCounter(m_SpawnedCount);
    ++*m_SpawnedCount;

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("cheepCheep", std::move(cheepCheep), position);
    GameManager::GetInstance().AttachToWorldObject(object);
}

float superMarioBros::CheepCheepSpawner::PickSpawnInterval() const
{
    return diji::RandNumber::GetRandomRangeFloat(m_CheepCheepData.spawnIntervalRange.x, m_CheepCheepData.spawnIntervalRange.y);
}

float superMarioBros::CheepCheepSpawner::PickSpawnHeight()
{
    const int heightCount = static_cast<int>(m_CheepCheepData.spawnHeights.size());
    const int allUsedMask = (1 << heightCount) - 1;
    if (m_UsedHeightsMask == allUsedMask)
        m_UsedHeightsMask = 0;

    int index = diji::RandNumber::GetRandomRangeInt(0, heightCount - 1);
    while ((m_UsedHeightsMask & (1 << index)) != 0)
        index = (index + 1) % heightCount;

    m_UsedHeightsMask |= 1 << index;
    return m_CheepCheepData.spawnHeights[static_cast<size_t>(index)];
}
