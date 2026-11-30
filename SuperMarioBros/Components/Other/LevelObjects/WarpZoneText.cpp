#include "WarpZoneText.h"

#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Player/BroadcastPlayerPosition.h"

void superMarioBros::WarpZoneText::Init()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    player->GetComponent<BroadcastPlayerPosition>()->OnPositionMileStoneReachedEvent.AddListener(this, &WarpZoneText::CheckActivation);
}

void superMarioBros::WarpZoneText::CheckActivation(const int milestone) const
{
    if (m_ActivationMilestone != milestone) return;

    SetActive(true);
}
