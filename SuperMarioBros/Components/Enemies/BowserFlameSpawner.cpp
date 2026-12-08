#include "BowserFlameSpawner.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../Player/BroadcastPlayerPosition.h"
#include "../Player/PlayerCharacter.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameManager.h"

void superMarioBros::BowserFlameSpawner::Init()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
    m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    player->GetComponent<BroadcastPlayerPosition>()->OnPositionMileStoneReachedEvent.AddListener(this, &BowserFlameSpawner::CheckActivation);
}

void superMarioBros::BowserFlameSpawner::FixedUpdate()
{
    if (m_IsWaitingForPlayer && HasPlayerReachedMarker())
    {
        m_IsWaitingForPlayer = false;
        Activate();
    }

    if (m_IsSpawning == false)
        return;

    if (GameManager::GetInstance().GetActiveFrenzy() != EnemyFrenzy::BowserFlame)
    {
        m_IsSpawning = false;
        Destroy();
        return;
    }

    if (m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    m_SpawnTimer -= diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    if (m_SpawnTimer > 0.0f)
        return;

    SpawnFlame();
    const std::vector<float>& frenzyDelays = m_IsHardMode ? m_BowserData.hardFrenzyDelays : m_BowserData.frenzyDelays;
    m_SpawnTimer = frenzyDelays[m_DelayIndex];
    m_DelayIndex = (m_DelayIndex + 1) % frenzyDelays.size();
}

void superMarioBros::BowserFlameSpawner::CheckActivation(const int milestone)
{
    if (m_ActivationMilestone != milestone) return;

    if (HasPlayerReachedMarker() == false)
    {
        m_IsWaitingForPlayer = true;
        return;
    }

    Activate();
}

void superMarioBros::BowserFlameSpawner::Activate()
{
    if (IsBowserActive())
    {
        Destroy();
        return;
    }

    GameManager::GetInstance().SetActiveFrenzy(EnemyFrenzy::BowserFlame);
    m_IsSpawning = true;
    m_SpawnTimer = 0.0f;
}

bool superMarioBros::BowserFlameSpawner::HasPlayerReachedMarker() const
{
    return m_PlayerColliderCompPtr->GetPosition().x >= static_cast<float>(m_ActivationMilestone) * GameData::GetInstance().GetWorldData().tileSize;
}

bool superMarioBros::BowserFlameSpawner::IsBowserActive()
{
    const diji::GameObject* bowser = diji::SceneManager::GetInstance().GetGameObject("bowser");
    return bowser != nullptr && bowser->IsActive();
}

void superMarioBros::BowserFlameSpawner::SpawnFlame() const
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BowserData.fireSound, false);

    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const int heightIndex = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_BowserData.frenzyFireHeights.size()) - 1);
    const float targetY = m_BowserData.frenzyFireHeights[static_cast<size_t>(heightIndex)];
    const sf::Vector2f position = { view.getCenter().x + view.getSize().x * 0.5f + m_BowserData.offscreenFireMargin, targetY };

    WorldBuilder::SpawnBowserFire(position, targetY, m_IsHardMode ? m_BowserData.hardFireSpeed : m_BowserData.fireSpeed);
}
