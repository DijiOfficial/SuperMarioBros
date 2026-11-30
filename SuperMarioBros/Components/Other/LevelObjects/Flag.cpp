#include "Flag.h"

#include "Engine/Components/Transform.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Player/PlayerCharacter.h"
#include "../../../Singletons/GameData.h"

void superMarioBros::Flag::Init()
{
    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnLevelFinishedEvent.AddListener(this, &Flag::StartAnimation);
}

void superMarioBros::Flag::StartAnimation()
{
    m_TimelinePtr = diji::SceneManager::GetInstance().CreateTimeline(GetOwner());

    constexpr float slideDistance = 540.0f;
    const float slideDuration = slideDistance * GameData::GetInstance().GetPlayerData().flagSlideTimePerUnit;

    auto &track = m_TimelinePtr->AddFloatTrack("MoveVertically");
    track.keys = { { .time= 0.0f, .value= 0.0f }, { .time= slideDuration, .value= slideDistance }, };
    
    diji::Transform* transformPtr = GetOwner()->GetRootComponent();
    sf::Vector2f originalPos = transformPtr->GetWorldPosition();
    
    track.onValue = [transformPtr, originalPos](const float y)
    {
        transformPtr->SetWorldPosition(sf::Vector2f{ originalPos.x, originalPos.y + y });
    };

    auto& [eventName, eventKeysVec] = m_TimelinePtr->AddEventTrack("OnAnimationEnd");
    eventKeysVec =
    {
        { .time= slideDuration, .callback= [&]()
            {
                OnFlagAnimationFinishedEvent.Broadcast();
                m_TimelinePtr->Stop();
            }
        }
    };
}


