#include "PiranhaPlant.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Transform.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Interfaces/Timeline.h"
#include "Engine/Singleton/SceneManager.h"
#include "../Player/PlayerCharacter.h"
#include "../../Singletons/GameManager.h"

void superMarioBros::PiranhaPlant::Start()
{
    BaseEnemy::Start();

    if (const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
    {
        m_PlayerTransformCompPtr = player->GetRootComponent();
        player->GetComponent<PlayerCharacter>()->OnHitByEnemyEvent.AddListener(this, &PiranhaPlant::PauseTimeline);
        player->GetComponent<PlayerCharacter>()->OnPoweringUpEvent.AddListener(this, &PiranhaPlant::PauseTimeline);
        player->GetComponent<PlayerCharacter>()->OnPipeTransitionEvent.AddListener(this, &PiranhaPlant::PauseTimeline);
        player->GetComponent<PlayerCharacter>()->OnPipeExitStartedEvent.AddListener(this, &PiranhaPlant::OnPipeExitStarted);
    }

    CreateTimeLine();
    m_TimelinePtr->Pause();
}

void superMarioBros::PiranhaPlant::Update()
{
    if (m_Paused) return;
    if (m_CanAttack == false) return;

    const float triggerDistance = GameData::GetInstance().GetPiranhaPlantData().triggerDistance;
    const float distance = m_TransformCompPtr->GetWorldPosition().x - m_PlayerTransformCompPtr->GetWorldPosition().x;
    if (distance * distance <= triggerDistance * triggerDistance) return;
    
    m_TimelinePtr->PlayFromStart();
    m_CanAttack = false;
    m_IsAttacking = true;
    m_IsEventTriggered = false;
}

void superMarioBros::PiranhaPlant::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused) return;
    if (other->GetTag() == "fireBall")
        return Kill(false, true);
}

void superMarioBros::PiranhaPlant::OnDestroy()
{
    BaseEnemy::OnDestroy();

    if (m_TimelinePtr)
        m_TimelinePtr->Stop();
    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
}

void superMarioBros::PiranhaPlant::Kill(const bool, const bool addPoints)
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    m_Paused = true;

    if (addPoints == false) return;
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), "200");
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(200);

    Destroy();
}

void superMarioBros::PiranhaPlant::CreateTimeLine()
{
    m_TimelinePtr = diji::SceneManager::GetInstance().CreateTimeline(GetOwner());

    auto &track = m_TimelinePtr->AddFloatTrack("MoveVertically");
    const PiranhaPlantData& piranhaPlantData = GameData::GetInstance().GetPiranhaPlantData();
    track.keys =
    {
        { .time= 0.0f, .value= 0.0f },
        { .time= piranhaPlantData.riseEndTime, .value= -piranhaPlantData.riseHeight },
        { .time= piranhaPlantData.lowerStartTime, .value= -piranhaPlantData.riseHeight },
        { .time= piranhaPlantData.lowerEndTime, .value= 0.0f },
    };

    m_HiddenPosition = m_TransformCompPtr->GetWorldPosition();
    const sf::Vector2f originalPos = m_HiddenPosition;
    const auto transformPtr = m_TransformCompPtr;
    track.onValue = [originalPos, transformPtr](const float y)
    {
        transformPtr->SetWorldPosition(sf::Vector2f{ originalPos.x, originalPos.y + y });
    };

    auto& [eventName, eventKeysVec] = m_TimelinePtr->AddEventTrack("OnAnimationEnd");
    eventKeysVec =
    {
        { .time= piranhaPlantData.lowerEndTime, .callback= [&]()
            {
                if (m_IsEventTriggered) return;
                m_IsEventTriggered = true;
                m_IsAttacking = false;

                m_TimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [&]()
                {
                    m_CanAttack = true;
                }, GameData::GetInstance().GetPiranhaPlantData().attackCooldown, false);
                m_TimelinePtr->Stop();
            }
        }
    };
}

void superMarioBros::PiranhaPlant::PauseTimeline() const
{
    m_TimelinePtr->Pause();
}

void superMarioBros::PiranhaPlant::PauseTimeline(const bool isPaused) const
{
    if (isPaused)
        m_TimelinePtr->Pause();
    else if (m_IsAttacking)
        m_TimelinePtr->Play();
}

void superMarioBros::PiranhaPlant::OnPipeExitStarted()
{
    const float triggerDistance = GameData::GetInstance().GetPiranhaPlantData().triggerDistance;
    const float distance = m_TransformCompPtr->GetWorldPosition().x - m_PlayerTransformCompPtr->GetWorldPosition().x;
    if (distance * distance > triggerDistance * triggerDistance) return;

    ResetToHiddenState();
}

void superMarioBros::PiranhaPlant::ResetToHiddenState()
{
    diji::TimerManager::GetInstance().ClearTimer(m_TimerHandle);
    m_TimelinePtr->Stop();
    m_TransformCompPtr->SetWorldPosition(m_HiddenPosition);

    m_IsAttacking = false;
    m_IsEventTriggered = false;
    m_CanAttack = true;
}
