#include "LevelEditorCommands.h"

#include "Engine/Core/GameObject.h"
#include "../Components/LevelEditor/MenuItems/BlockSelector.h"
#include "../Components/LevelEditor/SelectorControls.h"
#include "../Singletons/LevelEditorManager.h"

superMarioBros::MoveSelector::MoveSelector(diji::GameObject* actor, const sf::Vector2f& direction, const bool isStart)
    : GameActorCommands { actor }
    , m_Direction { direction }
    , m_IsStart { isStart }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::MoveSelector::Execute()
{
    m_Selector->Move(m_Direction, m_IsStart);
}

superMarioBros::SelectMenuItem::SelectMenuItem(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::SelectMenuItem::Execute()
{
    m_Selector->SelectCurrentMenuItem();
}

superMarioBros::ClearSpecialMenu::ClearSpecialMenu(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::ClearSpecialMenu::Execute()
{
    m_Selector->ClearOutOfSpecialMenu();
}

superMarioBros::OpenSaveMenu::OpenSaveMenu(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::OpenSaveMenu::Execute()
{
    m_Selector->OpenSaveMenu();
}

superMarioBros::OpenBlocksMenu::OpenBlocksMenu(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::OpenBlocksMenu::Execute()
{
    m_Selector->OpenBlocksMenu();
}

superMarioBros::SelectNextBlock::SelectNextBlock(diji::GameObject* actor, const bool isNext)
    : GameActorCommands { actor }
    , m_IsNext { isNext }
{
    m_Selector = actor->GetComponent<GridMenuItem>();
}

void superMarioBros::SelectNextBlock::Execute()
{
    if (LevelEditorManager::GetInstance().GetPendingMazeLoop().has_value())
        return;

    m_Selector->SelectNextOrPrevious(m_IsNext);
}

superMarioBros::DeleteHoveredItem::DeleteHoveredItem(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::DeleteHoveredItem::Execute()
{
    m_Selector->DeleteHoveredItem();
}

superMarioBros::ResizeMazeLoopPath::ResizeMazeLoopPath(diji::GameObject* actor, const int delta)
    : GameActorCommands { actor }
    , m_Delta { delta }
{
    m_Selector = actor->GetComponent<SelectorControls>();
}

void superMarioBros::ResizeMazeLoopPath::Execute()
{
    m_Selector->ResizeMazeLoopPath(m_Delta);
}

superMarioBros::CopyBlockHoveredPosition::CopyBlockHoveredPosition(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Selector = actor->GetComponent<BlockSelector>();
}

void superMarioBros::CopyBlockHoveredPosition::Execute()
{
    m_Selector->CopyBlockHoveredPosition();
}

void superMarioBros::ExitPlayTest::Execute()
{
    LevelEditorManager::GetInstance().StopPlayTest();
}
