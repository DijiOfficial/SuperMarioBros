#include "AirBubbleSpawner.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "AirBubble.h"
#include "PlayerCharacter.h"
#include "PlayerInputManager.h"
#include "PlayerSwimming.h"
#include "../../Singletons/GameManager.h"

void superMarioBros::AirBubbleSpawner::Init()
{
    m_PlayerCharacterCompPtr = GetOwner()->GetComponent<PlayerCharacter>();
    m_PlayerInputManagerCompPtr = GetOwner()->GetComponent<PlayerInputManager>();
    m_PlayerSwimmingCompPtr = GetOwner()->GetComponent<PlayerSwimming>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
}

void superMarioBros::AirBubbleSpawner::FixedUpdate()
{
    if (m_PlayerSwimmingCompPtr->IsSwimming() == false || m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    if (m_SpawnTimer > 0.0f)
    {
        m_SpawnTimer -= diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
        return;
    }

    if (m_BubbleCount >= m_AirBubbleData.maxBubbles)
        return;

    SpawnBubble();
    const int delayIndex = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_AirBubbleData.spawnDelays.size()) - 1);
    m_SpawnTimer = m_AirBubbleData.spawnDelays[static_cast<size_t>(delayIndex)];
}

void superMarioBros::AirBubbleSpawner::SpawnBubble()
{
    const sf::FloatRect playerAABB = m_ColliderCompPtr->GetAABB();
    const float offsetX = m_PlayerInputManagerCompPtr->IsLookingRight() ? m_AirBubbleData.spawnOffset.x : -m_AirBubbleData.spawnOffset.x;
    const sf::Vector2f position = { playerAABB.getCenter().x + offsetX, diji::PhysicsWorld::Bottom(playerAABB) + m_AirBubbleData.spawnOffset.y };

    auto bubble = std::make_unique<diji::GameObject>();
    bubble->SetObjectPosition(position);
    bubble->AddComponent<diji::TextureComp>(m_AirBubbleData.texture);
    bubble->AddComponent<diji::Render>();
    bubble->SetRenderLayer(GameData::GetInstance().GetWorldData().enemyRenderLayer);
    bubble->AddComponent<AirBubble>();
    bubble->GetComponent<AirBubble>()->OnDestroyedEvent.AddListener(this, &AirBubbleSpawner::OnAirBubbleDestroyed);
    ++m_BubbleCount;

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("airBubble", std::move(bubble), position);
    GameManager::GetInstance().AttachToWorldObject(object);
}

void superMarioBros::AirBubbleSpawner::OnAirBubbleDestroyed()
{
    --m_BubbleCount;
}
