#include "TimerScript.h"

#include "Engine/Components/ScoreCounter.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Player/PlayerCharacter.h"

void superMarioBros::TimerScript::Init()
{
    m_ScoreCounterCompPtr = GetOwner()->GetComponent<diji::ScoreCounter>();

    m_Timer = m_TickTime;
    m_ScoreCounterCompPtr->SetGoalScore(0);

    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnHitByEnemyEvent.AddListener([this]()
    {
        m_Paused = true;
    });

    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnFallingInHoleEvent.AddListener([this]()
    {
        m_Paused = true;
    });

    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnLevelFinishedEvent.AddListener([this]()
    {
        m_Paused = true;
        m_ScoreCounterCompPtr->OnGivenScoreReachedEvent.ClearAllListeners();
    });
    
    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnPoweringUpEvent.AddListener([this](const bool isPoweringUp)
    {
        m_Paused = isPoweringUp;
    });

    diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>()->OnPipeTransitionEvent.AddListener([this](const bool isInTransition)
    {
        m_Paused = isInTransition;
    });
}

void superMarioBros::TimerScript::Update()
{
    if (m_Paused) return;
    
    m_Timer -= m_TimeSingletonInstance.GetDeltaTime();

    if (m_Timer <= 0)
    {
        m_Timer += m_TickTime;
        m_ScoreCounterCompPtr->DecreaseScore();
        if (m_ScoreCounterCompPtr->GetScore() == 99)
            diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_warning.wav", false);
    }
}
