#include "Podoboo.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Core/GameState.h"
#include "../../Singletons/LevelEditorManager.h"

#include <algorithm>

void superMarioBros::Podoboo::Init()
{
    BaseEnemy::Init();

    const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
    if (isInEditor && LevelEditorManager::GetInstance().IsPlayTesting() == false)
        return;

    m_TransformCompPtr->SetWorldPosition(GetBelowScreenPosition());
}

void superMarioBros::Podoboo::Update()
{
    if (m_Paused) return;

    if (IsPastLeftEdge())
        Destroy();
}

void superMarioBros::Podoboo::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    m_JumpTimer -= deltaTime;

    if (m_IsWaitingForFirstJump)
    {
        MoveBelowScreen();
        if (m_JumpTimer > 0.0f)
            return;

        m_IsWaitingForFirstJump = false;
    }

    if (m_JumpTimer <= 0.0f)
        Launch();

    m_VerticalSpeed = std::min(m_VerticalSpeed + m_PodobooData.gravity * deltaTime, m_PodobooData.maxFallSpeed);

    sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    position.y += m_VerticalSpeed * deltaTime;
    m_TransformCompPtr->SetWorldPosition(position);
    m_TransformCompPtr->SetWorldRotation(sf::degrees(m_VerticalSpeed > 0.0f ? 180.0f : 0.0f));
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::Podoboo::Launch()
{
    MoveBelowScreen();
    m_VerticalSpeed = -diji::RandNumber::GetRandomRangeFloat(m_PodobooData.launchSpeedRange.x, m_PodobooData.launchSpeedRange.y);
    m_JumpTimer = PickJumpInterval();
}

void superMarioBros::Podoboo::MoveBelowScreen() const
{
    m_TransformCompPtr->SetWorldPosition(GetBelowScreenPosition());
    m_ColliderCompPtr->SyncTransform();
}

sf::Vector2f superMarioBros::Podoboo::GetBelowScreenPosition() const
{
    return sf::Vector2f{ m_TransformCompPtr->GetWorldPosition().x, GetScreenBottom() + m_PodobooData.spawnBelowScreen };
}

float superMarioBros::Podoboo::PickJumpInterval() const
{
    const int index = diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(m_PodobooData.jumpIntervals.size()) - 1);
    return m_PodobooData.jumpIntervals[static_cast<size_t>(index)];
}

float superMarioBros::Podoboo::GetScreenBottom() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    return view.getCenter().y + view.getSize().y * 0.5f;
}

bool superMarioBros::Podoboo::IsPastLeftEdge() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float leftEdge = view.getCenter().x - view.getSize().x * 0.5f - static_cast<float>(m_PodobooData.frameSize.x);
    return m_TransformCompPtr->GetWorldPosition().x < leftEdge;
}
