#include "BulletBillCannon.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "BulletBill.h"
#include "../Player/PlayerCharacter.h"
#include "../../Helpers/WorldBuilder.h"

#include <algorithm>
#include <cmath>

void superMarioBros::BulletBillCannon::Init()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar");
    m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
    m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::BulletBillCannon::FixedUpdate()
{
    if (m_PlayerCharacterCompPtr->IsDeadOrPaused() || IsOnScreen() == false)
        return;

    m_FrameTimer += diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    while (m_FrameTimer >= m_BulletBillData.cannonFrameTime)
    {
        m_FrameTimer -= m_BulletBillData.cannonFrameTime;
        RunCannonFrame();
    }
}

void superMarioBros::BulletBillCannon::RunCannonFrame()
{
    const int freeSlots = m_BulletBillData.maxBullets - m_BulletCount;
    const int tickSlots = std::min(freeSlots, m_BulletBillData.cannonTickSlots);
    for (int slot = 0; slot < tickSlots; ++slot)
    {
        if (diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) >= m_BulletBillData.cannonPickChance)
            continue;

        if (m_FireTimer > 0)
        {
            --m_FireTimer;
            continue;
        }

        m_FireTimer = m_BulletBillData.cannonTimerReset;
        Fire();
        return;
    }
}

void superMarioBros::BulletBillCannon::Fire()
{
    const sf::Vector2f cannonPosition = m_TransformCompPtr->GetWorldPosition();
    const float playerX = m_PlayerColliderCompPtr->GetPosition().x;
    if (std::abs(playerX - cannonPosition.x) < m_BulletBillData.playerTooCloseDistance)
        return;

    const float speed = playerX < cannonPosition.x ? -m_BulletBillData.speed : m_BulletBillData.speed;
    BulletBill* bulletBill = WorldBuilder::SpawnBulletBill(cannonPosition, speed);
    bulletBill->OnDestroyedEvent.AddListener(this, &BulletBillCannon::OnBulletBillDestroyed);
    ++m_BulletCount;
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BulletBillData.fireSound, false);
}

void superMarioBros::BulletBillCannon::OnBulletBillDestroyed()
{
    --m_BulletCount;
}

bool superMarioBros::BulletBillCannon::IsOnScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    return std::abs(m_TransformCompPtr->GetWorldPosition().x - view.getCenter().x) <= view.getSize().x * 0.5f;
}
