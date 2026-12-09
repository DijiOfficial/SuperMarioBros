#include "SelectorControls.h"

#include "Engine/Components/Render.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimerManager.h"
#include "MenuItems/BlockSelector.h"
#include "MenuItems/LoadMenu.h"
#include "MenuItems/SaveMenu.h"
#include "Selector.h"
#include "../../Singletons/GameData.h"
#include "../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

template<typename T>
void superMarioBros::SelectorControls::ChooseMenuItem()
{
    const auto it = std::ranges::find_if(m_MenuEntries, [](const MenuEntry& entry)
    {
        return entry.menuItemPtr->GetOwner()->GetComponent<T>() != nullptr;
    });

    if (it == m_MenuEntries.end())
        return;

    ChooseMenuItem(static_cast<int>(it - m_MenuEntries.begin()));
}

void superMarioBros::SelectorControls::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();

    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    m_ArenaBoundsHorizontal.y = worldData.arenaSize.x - worldData.tileSize * 0.5f;

    for (MenuItem* menuItem : m_MenuItems)
        menuItem->SetMenuArrow(m_MenuArrowRef);

    m_RenderCompPtr = GetOwner()->GetComponent<diji::Render>();
    
    auto canvasSelector = std::make_unique<diji::GameObject>();
    canvasSelector->AddComponent<diji::TextureComp>("graphics/squareWhiteSmaller50.png");
    const auto& renderComp = canvasSelector->AddComponent<diji::Render>(m_MenuRenderRatio);
    renderComp->SetRenderLayer(2);
    m_CanvasSelector = diji::SceneManager::GetInstance().SpawnGameObject("CanvasSelector", std::move(canvasSelector), sf::Vector2f{ 0.0f, 0.0f });
    diji::SceneManager::GetInstance().SetGameObjectAsCanvasObject(m_CanvasSelector);
    m_CanvasSelector->SetActive(false);

    LevelEditorManager::GetInstance().OnPlayTestToggledEvent.AddListener(this, &SelectorControls::OnPlayTestToggled);
}

void superMarioBros::SelectorControls::OnPlayTestToggled(const bool isPlayTesting)
{
    if (isPlayTesting)
    {
        diji::TimerManager::GetInstance().ClearTimer(m_MoveTimerHandle);
        m_IsInMenu = false;
        m_DisableMovement = false;
        m_ShouldExitMenuOnClose = false;
        m_CanvasSelector->SetActive(false);
        m_RenderCompPtr->DisableRender();
        m_SelectorRef->DisablePreview();
        return;
    }

    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const sf::Vector2f& exitPosition = LevelEditorManager::GetInstance().GetPlayTestExitPosition();
    const float x = std::floor(exitPosition.x / tileSize) * tileSize + tileSize * 0.5f;
    const float y = std::floor(exitPosition.y / tileSize) * tileSize + tileSize * 0.5f;
    m_TransformCompPtr->SetWorldPosition(sf::Vector2f
    {
        std::clamp(x, m_ArenaBoundsHorizontal.x, m_ArenaBoundsHorizontal.y),
        std::clamp(y, m_ArenaBoundsVertical.x, m_ArenaBoundsVertical.y)
    });

    m_RenderCompPtr->EnableRender();
    m_SelectorRef->EnablePreview();
}

void superMarioBros::SelectorControls::Start()
{
    m_SelectorRef = GetOwner()->GetComponent<Selector>();
    
    diji::TimerManager::GetInstance().DelayUntilNextTick([&]
    {
        m_MenuEntries.clear();
        m_MenuRowYPositions.clear();

        for (MenuItem* menuItem : m_MenuItems)
        {
            const sf::Vector2f position = menuItem->GetOwner()->GetObjectPosition();
            m_MenuEntries.push_back({ .xPosition= static_cast<int>(position.x), .yPosition= static_cast<int>(position.y), .menuItemPtr= menuItem });
            m_MenuRowYPositions.push_back(static_cast<int>(position.y));
        }

        std::ranges::sort(m_MenuEntries,
            [](const MenuEntry& a, const MenuEntry& b)
            {
                return a.yPosition != b.yPosition ? a.yPosition < b.yPosition : a.xPosition < b.xPosition;
            });

        std::ranges::sort(m_MenuRowYPositions);
        const auto [firstDuplicate, lastDuplicate] = std::ranges::unique(m_MenuRowYPositions);
        m_MenuRowYPositions.erase(firstDuplicate, lastDuplicate);
    });
}

void superMarioBros::SelectorControls::Move(const sf::Vector2f& direction, const bool isStart)
{
    if (m_SelectorRef->IsDrawingMazeLoopPath())
    {
        diji::TimerManager::GetInstance().ClearTimer(m_MoveTimerHandle);
        if (isStart == false)
            return;

        m_SelectorRef->MoveEditedLevelObject(direction);
        m_MoveTimerHandle = diji::TimerManager::GetInstance().SetTimer(this,
            [this, direction]()
            {
                if (m_SelectorRef->IsDrawingMazeLoopPath())
                    m_SelectorRef->MoveEditedLevelObject(direction);
            },
            GameData::GetInstance().GetEditorData().selectorRepeatMoveDelay, true, GameData::GetInstance().GetEditorData().selectorInitialMoveDelay
        );
        return;
    }

    if (m_SelectorRef->IsEditingLevelObject())
    {
        if (isStart)
            m_SelectorRef->MoveEditedLevelObject(direction);
        return;
    }

    if  (m_DisableMovement)
    {
        m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->Move(direction, isStart);
        return;
    }
    
    if (isStart)
    {
        diji::TimerManager::GetInstance().ClearTimer(m_MoveTimerHandle);

        if (CanMove(direction) == false)
            return;

        m_TransformCompPtr->AddWorldOffset(sf::Vector2f{ direction.x * GameData::GetInstance().GetWorldData().tileSize, direction.y * GameData::GetInstance().GetWorldData().tileSize });
        m_SelectorRef->UpdatePreviewItems();
        m_MoveTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, 
            [this, direction]()
            {
                if (CanMove(direction) == false)
                    return;

                m_TransformCompPtr->AddWorldOffset(sf::Vector2f{ direction.x * GameData::GetInstance().GetWorldData().tileSize, direction.y * GameData::GetInstance().GetWorldData().tileSize });
                m_SelectorRef->UpdatePreviewItems();
            },
            GameData::GetInstance().GetEditorData().selectorRepeatMoveDelay, true, GameData::GetInstance().GetEditorData().selectorInitialMoveDelay
        );

        return;
    }

    diji::TimerManager::GetInstance().ClearTimer(m_MoveTimerHandle);
}

void superMarioBros::SelectorControls::OpenSaveMenu()
{
    if (m_SelectorRef->IsEditingLevelObject())
        return;

    if (m_DisableMovement)
    {
        ClearOutOfSpecialMenu();
        return;
    }
    
    EnterMenu();
    m_IsInMenu = true;
    ChooseMenuItem<SaveMenu>();
    SelectCurrentMenuItem();
}

void superMarioBros::SelectorControls::OpenBlocksMenu()
{
    if (m_SelectorRef->IsEditingLevelObject())
        return;

    if (m_DisableMovement)
    {
        ClearOutOfSpecialMenu();
        return;
    }
    
    EnterMenu();
    m_IsInMenu = true;
    ChooseMenuItem<BlockSelector>();
    SelectCurrentMenuItem();
}

void superMarioBros::SelectorControls::OpenWarpTargetMenu()
{
    m_ShouldExitMenuOnClose = true;
    EnterMenu();
    m_IsInMenu = true;
    ChooseMenuItem<LoadMenu>();
    SelectCurrentMenuItem();
}

void superMarioBros::SelectorControls::SelectCurrentMenuItem()
{
    if (m_SelectorRef->IsEditingLevelObject())
    {
        m_SelectorRef->ConfirmLevelObjectEdit();
        return;
    }

    if (m_IsInMenu == false)
    {
        m_SelectorRef->TryPlaceItem();
        return;
    }
    
    if (m_MenuEntries.empty())
        return;

    if (m_DisableMovement)
    {
        if (m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->Select())
            return;

        ResetSpecialMenu();
        return;
    }

    m_DisableMovement = m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->ActivateMenu();
}

void superMarioBros::SelectorControls::DeleteHoveredItem() const
{
    if (m_SelectorRef->IsDrawingMazeLoopPath())
    {
        m_SelectorRef->UndoMazeLoopPathStep();
        return;
    }

    if (m_IsInMenu || m_SelectorRef->IsEditingLevelObject())
        return;

    m_SelectorRef->DeleteHoveredItem();
}

void superMarioBros::SelectorControls::ResizeMazeLoopPath(const int delta) const
{
    m_SelectorRef->ResizeMazeLoopPathThickness(delta);
}

void superMarioBros::SelectorControls::ClearOutOfSpecialMenu()
{
    if (m_SelectorRef->IsEditingLevelObject())
    {
        m_SelectorRef->CancelLevelObjectEdit();
        return;
    }

    if (m_IsInMenu == false)
    {
        m_SelectorRef->TryHoldPlaceItem();
        return;
    }
    
    if  (m_DisableMovement == false)
        return;

    if (m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->Return())
        return;
        
    ResetSpecialMenu();
}

void superMarioBros::SelectorControls::TrySetCanvasSelector(const sf::Vector2f& pos) const
{
    m_CanvasSelector->SetObjectPosition(pos);
}

bool superMarioBros::SelectorControls::CanMove(const sf::Vector2f& dir)
{
    const bool isMovingX = diji::Helpers::AreFloatEqual(dir.x, 0.0f) == false;
    if (isMovingX && CheckForMenuMovementX(dir))
        return false;
    
    const bool isMovingY = diji::Helpers::AreFloatEqual(dir.y, 0.0f) == false;
    if (isMovingY && CheckForMenuMovementY(dir))
        return false;
    
    const auto pos = m_TransformCompPtr->GetWorldPosition();
    const bool canMoveX = (dir.x < 0 && pos.x <= m_ArenaBoundsHorizontal.x) ||(dir.x > 0 && pos.x >= m_ArenaBoundsHorizontal.y);
    const bool canMoveY = (dir.y > 0 && pos.y >= m_ArenaBoundsVertical.y) || (dir.y < 0 && pos.y <= m_ArenaBoundsVertical.x);
    const bool canMove = (canMoveX || canMoveY) == false;
    
    return canMove;
}

bool superMarioBros::SelectorControls::CheckForMenuMovementX(const sf::Vector2f& dir)
{
    if (m_IsInMenu == false || m_MenuEntries.empty())
        return false;
    
    const int rowYPosition = m_MenuEntries[m_CurrentMenuIndex].yPosition;
    const auto rowBegin = std::ranges::find(m_MenuEntries, rowYPosition, &MenuEntry::yPosition);
    const auto rowEnd = std::find_if(rowBegin, m_MenuEntries.end(), [rowYPosition](const MenuEntry& entry) { return entry.yPosition != rowYPosition; });

    const int rowStart = static_cast<int>(rowBegin - m_MenuEntries.begin());
    const int rowCount = static_cast<int>(rowEnd - rowBegin);
    const int delta = dir.x > 0.0f ? 1 : -1;

    ChooseMenuItem(rowStart + (m_CurrentMenuIndex - rowStart + delta + rowCount) % rowCount);
    return true;
}

bool superMarioBros::SelectorControls::CheckForMenuMovementY(const sf::Vector2f& dir)
{
    const sf::Vector2f pos = m_TransformCompPtr->GetWorldPosition();
    if (m_IsInMenu && m_MenuEntries.empty() == false)
    {
        const int currentRow = GetCurrentMenuRow();
        const int currentX = m_MenuEntries[m_CurrentMenuIndex].xPosition;
        const int lastRow = static_cast<int>(m_MenuRowYPositions.size()) - 1;

        if (dir.y < 0 && currentRow > 0)
        {
            ChooseMenuItem(FindClosestMenuEntryInRow(m_MenuRowYPositions[currentRow - 1], currentX));
            return true;
        }

        if (dir.y > 0 && currentRow < lastRow)
        {
            ChooseMenuItem(FindClosestMenuEntryInRow(m_MenuRowYPositions[currentRow + 1], currentX));
            return true;
        }
    }

    if (m_IsInMenu && dir.y > 0) // Exit Menu
    {
        m_CanvasSelector->SetActive(false);
        m_RenderCompPtr->EnableRender();
        m_SelectorRef->EnablePreview();
        
        m_IsInMenu = false;
        return true;
    }

    if (m_IsInMenu == false && dir.y < 0 && diji::Helpers::AreFloatEqual(pos.y, m_ArenaBoundsVertical.x))
    {
        EnterMenu();
        
        m_IsInMenu = true;
        return true;
    }
    
    return m_IsInMenu;
}

void superMarioBros::SelectorControls::EnterMenu()
{
    const sf::Vector2f pos = m_TransformCompPtr->GetWorldPosition();
    if (m_MenuRowYPositions.empty() == false)
        ChooseMenuItem(FindClosestMenuEntryInRow(m_MenuRowYPositions.back(), static_cast<int>(pos.x)));

    m_CanvasSelector->SetActive(true);
    m_RenderCompPtr->DisableRender();
    m_SelectorRef->DisablePreview();
}

void superMarioBros::SelectorControls::ResetSpecialMenu()
{
    m_DisableMovement = false;
    m_IsInMenu = true;
    m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->CloseMenu();
    ChooseMenuItem(m_CurrentMenuIndex);

    if (m_MenuEntries[m_CurrentMenuIndex].menuItemPtr->IsExitingMenuOnClose() || m_ShouldExitMenuOnClose)
    {
        m_ShouldExitMenuOnClose = false;
        Move(sf::Vector2f{ 0.0f, 1.0f } ,true);
    }
}

int superMarioBros::SelectorControls::FindClosestMenuEntryInRow(const int rowYPosition, const int x) const
{
    int closestIndex = 0;
    int closestDistance = std::numeric_limits<int>::max();
    for (int index = 0; index < static_cast<int>(m_MenuEntries.size()); ++index)
    {
        if (m_MenuEntries[index].yPosition != rowYPosition)
            continue;

        const int distance = std::abs(m_MenuEntries[index].xPosition - x);
        if (distance < closestDistance)
        {
            closestDistance = distance;
            closestIndex = index;
        }
    }

    return closestIndex;
}

int superMarioBros::SelectorControls::GetCurrentMenuRow() const
{
    const auto it = std::ranges::find(m_MenuRowYPositions, m_MenuEntries[m_CurrentMenuIndex].yPosition);
    return static_cast<int>(it - m_MenuRowYPositions.begin());
}

void superMarioBros::SelectorControls::ChooseMenuItem(int index)
{
    if (m_MenuEntries.empty())
        return;

    index = std::clamp(index, 0, static_cast<int>(m_MenuEntries.size()) - 1);
    m_CurrentMenuIndex = index;
    m_CanvasSelector->SetObjectPosition(sf::Vector2f{ static_cast<float>(m_MenuEntries[index].xPosition), static_cast<float>(m_MenuEntries[index].yPosition) });
}
