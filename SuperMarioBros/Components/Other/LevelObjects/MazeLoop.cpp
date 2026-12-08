#include "MazeLoop.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Player/PlayerInputManager.h"
#include "../../../Singletons/GameData.h"
#include "../../../Singletons/GameManager.h"

#include <cmath>
#include <format>
#include <iostream>

superMarioBros::MazeLoop::MazeLoop(diji::GameObject* ownerPtr, MazeLoopInfo mazeLoopInfo, const int layoutColumn)
    : Component{ ownerPtr }
    , m_MazeLoopInfo{std::move(mazeLoopInfo )}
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
        CheckPlayerOnPath();

    const float cameraRight = GetCameraRight();
    const float triggerX = static_cast<float>(m_LayoutColumn - 1) * GameData::GetInstance().GetWorldData().tileSize;
    const bool hasReachedTrigger = m_LastCameraRight < triggerX && cameraRight >= triggerX;
    m_LastCameraRight = cameraRight;

    if (hasReachedTrigger)
        std::cout << std::format("[MazeLoop {}] seam reached, {}\n", m_MazeLoopInfo.triggerColumn, m_HasLeftPath ? "REPEATING" : "passed");

    if (hasReachedTrigger == false || m_HasLeftPath == false)
        return;

    GameManager::GetInstance().RepeatMazeLoop(m_LayoutColumn, m_MazeLoopInfo);
}

float superMarioBros::MazeLoop::GetCameraRight() const
{
    const sf::View& view = m_CameraCompPtr->GetCameraView();
    return view.getCenter().x + view.getSize().x * 0.5f;
}

void superMarioBros::MazeLoop::CheckPlayerOnPath()
{
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const sf::FloatRect bounds = m_PlayerColliderCompPtr->GetAABB();
    const int playerLayoutColumn = static_cast<int>(std::floor((bounds.position.x + bounds.size.x * 0.5f) / tileSize));

    const GameManager& gameManager = GameManager::GetInstance();
    if (playerLayoutColumn < 0 || playerLayoutColumn >= gameManager.GetCols())
        return;

    const int pathColumn = m_MazeLoopInfo.triggerColumn - (m_LayoutColumn - playerLayoutColumn);
    if (gameManager.GetSourceColumn(playerLayoutColumn) != pathColumn)
        return;

    const MazeLoopPathColumn* pathColumnInfo = m_MazeLoopInfo.FindPathColumn(pathColumn);
    if (pathColumnInfo == nullptr)
        return;

    const int feetRow = static_cast<int>(std::round((bounds.position.y + bounds.size.y) / tileSize)) - 1;
    if (feetRow < pathColumnInfo->firstRow || feetRow > pathColumnInfo->lastRow)
    {
        if (m_HasLeftPath == false)
        {
            std::cout << std::format("[MazeLoop {}] left the path at column {}: feet row {}, path rows {}-{}\n", m_MazeLoopInfo.triggerColumn, pathColumn, feetRow, pathColumnInfo->firstRow, pathColumnInfo->lastRow);
            std::cout.flush();
        }

        m_HasLeftPath = true;
    }
}
