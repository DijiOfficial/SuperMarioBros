#include "AirBubble.h"

#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "PlayerCharacter.h"

superMarioBros::AirBubble::AirBubble(diji::GameObject* ownerPtr, std::shared_ptr<int> bubbleCount)
    : Component{ ownerPtr }
    , m_BubbleCount{ std::move(bubbleCount) }
{
}

void superMarioBros::AirBubble::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
}

void superMarioBros::AirBubble::FixedUpdate()
{
    if (m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    const int speedIndex = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_AirBubbleData.riseSpeeds.size()) - 1);
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.y -= m_AirBubbleData.riseSpeeds[static_cast<size_t>(speedIndex)] * diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_TransformCompPtr->SetWorldPosition(position);

    if (position.y < m_AirBubbleData.removeY)
        Destroy();
}

void superMarioBros::AirBubble::OnDestroy()
{
    if (m_BubbleCount != nullptr)
        --*m_BubbleCount;
}
