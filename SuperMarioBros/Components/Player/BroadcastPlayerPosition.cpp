#include "BroadcastPlayerPosition.h"

#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "../../Singletons/GameData.h"

#include <cmath>

void superMarioBros::BroadcastPlayerPosition::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::BroadcastPlayerPosition::LateUpdate()
{
    const int currentXMilestone = m_IsFirstUpdate ? m_LastBroadcastedMileStone + GameData::GetInstance().GetWorldData().firstPlayerMilestone : static_cast<int>(std::floor(m_TransformCompPtr->GetWorldPosition().x / GameData::GetInstance().GetWorldData().tileSize));
    m_IsFirstUpdate = false;
    
    if (currentXMilestone >= m_LastBroadcastedMileStone)
    {
        for (int milestone = m_LastBroadcastedMileStone + 1; milestone <= currentXMilestone; ++milestone)
        {
            OnPositionMileStoneReachedEvent.Broadcast(milestone);
        }
        
        m_LastBroadcastedMileStone = currentXMilestone;
    }
}
