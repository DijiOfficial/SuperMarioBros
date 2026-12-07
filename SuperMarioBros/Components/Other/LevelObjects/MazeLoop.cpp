#include "MazeLoop.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Player/PlayerInputManager.h"
#include "../../../Singletons/GameData.h"
#include "../../../Singletons/GameManager.h"

#include <cmath>

superMarioBros::MazeLoop::MazeLoop(diji::GameObject* ownerPtr, const MazeLoopInfo& mazeLoopInfo, const int layoutColumn)
    : Component{ ownerPtr }
    , m_MazeLoopInfo{ mazeLoopInfo }
    , m_LayoutColumn{ layoutColumn }
{
}

void superMarioBros::MazeLoop::Init()
{
    const diji::SceneManager& sceneManager = diji::SceneManager::GetInstance();
    m_CameraCompPtr = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();

    const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar");
    m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    m_PlayerInputManagerCompPtr = player->GetComponent<PlayerInputManager>();
}

void superMarioBros::MazeLoop::Start()
{
    m_LastCameraRight = GetCameraRight();
}

void superMarioBros::MazeLoop::FixedUpdate()
{
    if (m_PlayerInputManagerCompPtr->IsOnGround())
        m_LastGroundedRow = GetPlayerStandingRow();

    const float cameraRight = GetCameraRight();
    const float checkX = static_cast<float>(m_LayoutColumn - 1) * GameData::GetInstance().GetWorldData().tileSize;
    const bool hasReachedCheck = m_LastCameraRight < checkX && cameraRight >= checkX;
    m_LastCameraRight = cameraRight;

    if (hasReachedCheck == false || HasPlayerPassed())
        return;

    GameManager::GetInstance().RepeatMazeLoop(m_LayoutColumn, m_MazeLoopInfo);
}

float superMarioBros::MazeLoop::GetCameraRight() const
{
    const sf::View& view = m_CameraCompPtr->GetCameraView();
    return view.getCenter().x + view.getSize().x * 0.5f;
}

int superMarioBros::MazeLoop::GetPlayerStandingRow() const
{
    const sf::FloatRect bounds = m_PlayerColliderCompPtr->GetAABB();
    return static_cast<int>(std::round((bounds.position.y + bounds.size.y) / GameData::GetInstance().GetWorldData().tileSize));
}

bool superMarioBros::MazeLoop::HasPlayerPassed() const
{
    return m_LastGroundedRow >= m_MazeLoopInfo.firstPassRow && m_LastGroundedRow <= m_MazeLoopInfo.lastPassRow;
}
