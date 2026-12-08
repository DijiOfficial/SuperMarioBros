#include "Blooper.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"

superMarioBros::Blooper::Blooper(diji::GameObject* ownerPtr, const bool isHardMode)
    : SwimmingEnemy{ ownerPtr, GameData::GetInstance().GetBlooperData().points, static_cast<float>(GameData::GetInstance().GetBlooperData().frameSize.x) }
    , m_IsHardMode{ isHardMode }
{
}

void superMarioBros::Blooper::Start()
{
    BaseEnemy::Start();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
}

void superMarioBros::Blooper::Swim(const float deltaTime)
{
    TryTurnTowardsPlayer(deltaTime);

    if (m_State == BlooperState::Swimming)
        UpdateSwimming(deltaTime);
    else
        UpdateFloating(deltaTime);
}

void superMarioBros::Blooper::UpdateSwimming(const float deltaTime)
{
    m_StepTimer += deltaTime;
    if (m_StepTimer >= m_BlooperData.speedStepTime)
    {
        m_StepTimer -= m_BlooperData.speedStepTime;
        if (m_IsAccelerating)
        {
            ++m_SpeedStep;
            m_IsAccelerating = m_SpeedStep < m_BlooperData.maxSpeedStep;
        }
        else
        {
            --m_SpeedStep;
        }

        if (m_SpeedStep <= 0)
        {
            StartFloating();
            return;
        }
    }

    const float speed = static_cast<float>(m_SpeedStep) * m_BlooperData.speedPerStep;
    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.x += m_Direction * speed * deltaTime;

    const float risenY = position.y - speed * deltaTime;
    if (risenY - static_cast<float>(m_BlooperData.frameSize.y) * 0.5f >= m_BlooperData.minTopY)
        position.y = risenY;

    m_TransformCompPtr->SetWorldPosition(position);
}

void superMarioBros::Blooper::UpdateFloating(const float deltaTime)
{
    if (m_FloatTimer <= 0.0f && IsHighAbovePlayer() == false)
    {
        StartSwimming();
        return;
    }

    m_FloatTimer -= deltaTime;

    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.y += m_BlooperData.sinkSpeed * deltaTime;
    m_TransformCompPtr->SetWorldPosition(position);
}

void superMarioBros::Blooper::StartSwimming()
{
    m_State = BlooperState::Swimming;
    m_StepTimer = 0.0f;
    m_SpeedStep = 0;
    m_IsAccelerating = true;
    SetFrame(m_BlooperData.swimFrame);
}

void superMarioBros::Blooper::StartFloating()
{
    m_State = BlooperState::Floating;
    m_SpeedStep = 0;
    m_FloatTimer = m_BlooperData.minFloatTime;
    SetFrame(m_BlooperData.floatFrame);
}

void superMarioBros::Blooper::TryTurnTowardsPlayer(const float deltaTime)
{
    if (m_PlayerColliderCompPtr == nullptr) return;

    const float directionChecksPerSecond = m_IsHardMode ? m_BlooperData.hardDirectionChecksPerSecond : m_BlooperData.directionChecksPerSecond;
    if (diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) >= directionChecksPerSecond * deltaTime)
        return;

    m_Direction = m_PlayerColliderCompPtr->GetPosition().x < m_TransformCompPtr->GetWorldPosition().x ? -1.0f : 1.0f;
}

bool superMarioBros::Blooper::IsHighAbovePlayer() const
{
    if (m_PlayerColliderCompPtr == nullptr)
        return false;

    const float bottom = m_TransformCompPtr->GetWorldPosition().y + static_cast<float>(m_BlooperData.frameSize.y) * 0.5f;
    const float playerFeet = diji::PhysicsWorld::Bottom(m_PlayerColliderCompPtr->GetAABB());
    return bottom < playerFeet - m_BlooperData.attackHeightAboveFeet;
}

void superMarioBros::Blooper::SetFrame(const int frame) const
{
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(frame);
    m_SpriteRenderCompPtr->UpdateFrame();
}
