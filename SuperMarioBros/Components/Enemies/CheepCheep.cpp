#include "CheepCheep.h"

#include "Engine/Components/Transform.h"
#include "Engine/Singleton/RandNumber.h"

superMarioBros::CheepCheep::CheepCheep(diji::GameObject* ownerPtr, const bool isRed)
    : SwimmingEnemy{ ownerPtr, GameData::GetInstance().GetCheepCheepData().points, static_cast<float>(GameData::GetInstance().GetCheepCheepData().frameSize.x) }
{
    m_Speed = -(isRed ? m_CheepCheepData.redSpeed : m_CheepCheepData.greySpeed);
}

void superMarioBros::CheepCheep::Start()
{
    BaseEnemy::Start();

    m_SpawnY = m_TransformCompPtr->GetWorldPosition().y;
    m_VerticalDirection = diji::RandNumber::GetRandomRangeInt(0, 1) == 0 ? -1.0f : 1.0f;
}

void superMarioBros::CheepCheep::OnDestroy()
{
    SwimmingEnemy::OnDestroy();

    if (m_SpawnCounter != nullptr)
        --*m_SpawnCounter;
}

void superMarioBros::CheepCheep::Swim(const float deltaTime)
{
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.x += m_Speed * deltaTime;
    position.y += m_VerticalDirection * m_CheepCheepData.bobSpeed * deltaTime;
    if ((position.y - m_SpawnY) * m_VerticalDirection > m_CheepCheepData.bobRange)
        m_VerticalDirection = -m_VerticalDirection;

    m_TransformCompPtr->SetWorldPosition(position);
}
