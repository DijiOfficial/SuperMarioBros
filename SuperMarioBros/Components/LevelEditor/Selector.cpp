#include "Selector.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/Engine.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "SelectorControls.h"
#include "../Backgrounds/BackgroundHandler.h"
#include "../Enemies/BaseEnemy.h"
#include "../Other/LevelObjects/BalanceLift.h"
#include "../../Helpers/MarioHelpers.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameData.h"
#include "../../Singletons/GameManager.h"
#include "../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <ranges>
#include <SFML/Window/Keyboard.hpp>

void superMarioBros::Selector::Init()
{
    LevelEditorManager::GetInstance().Init();
    BuildPaletteMaps();

    const sf::Vector2f startPos = LevelEditorManager::GetInstance().m_SelectorPosition;
    if (diji::Helpers::AreVectorsEqual(startPos, sf::Vector2f{ 0.0f, 0.0f }) == false)
    {
        GetOwner()->SetObjectPosition(startPos);
    }

    CreateBackgroundTexture();
    CreateCoverModeBadge();
    CreateRefusalText();
    
    m_ItemTemplateUPtr = std::make_unique<diji::GameObject>();
    m_TemplateSpriteRenderComp = m_ItemTemplateUPtr->AddComponent<diji::SpriteRenderComponent>(TILES_SELECTION_SHEET, sf::Vector2i{ 50, 50 }, 1, 1.0f);

    m_EnemyTemplateUPtr = std::make_unique<diji::GameObject>();
    m_EnemyTemplateSpriteRenderComp = m_EnemyTemplateUPtr->AddComponent<diji::SpriteRenderComponent>(ENEMIES_SELECTION_SHEET, sf::Vector2i{ 50, 50 }, 1, 1.0f);

    m_PlatformArrowTemplateUPtr = std::make_unique<diji::GameObject>();
    m_PlatformArrowTemplateUPtr->AddComponent<diji::SpriteRenderComponent>(PLATFORM_ARROWS_SHEET, sf::Vector2i{ 50, 50 }, 1, 1.0f);
    m_MazeLoopMarkerTemplateUPtr = std::make_unique<diji::GameObject>();
    m_MazeLoopMarkerTemplateUPtr->AddComponent<diji::SpriteRenderComponent>(MAZE_LOOP_MARKERS_SHEET, sf::Vector2i{ 50, 50 }, 1, 1.0f);
    m_HardEnemyBadgeTemplateUPtr = std::make_unique<diji::GameObject>();
    m_HardEnemyBadgeTemplateUPtr->AddComponent<diji::SpriteRenderComponent>(HARD_ENEMY_BADGE, sf::Vector2i{ 50, 50 }, 1, 1.0f);

    LevelEditorManager::GetInstance().OnLevelLoadedEvent.AddListener(this, &Selector::CreateAllSpecialBlocks);
    LevelEditorManager::GetInstance().OnMapInfoChangedEvent.AddListener(this, &Selector::RefreshMarkers);
    LevelEditorManager::GetInstance().OnWarpTargetChosenEvent.AddListener(this, &Selector::SelectArrivalTool);
    LevelEditorManager::GetInstance().OnPlayTestToggledEvent.AddListener(this, &Selector::OnPlayTestToggled);
    LevelEditorManager::GetInstance().OnCoverModeChangedEvent.AddListener(this, &Selector::RefreshCoverModeBadge);
    SetRenderLayer(3);
}

void superMarioBros::Selector::Start()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
    m_SelectorControlsRef = GetOwner()->GetComponent<SelectorControls>();

    if (const auto camera = diji::SceneManager::GetInstance().GetMainCamera())
        camera->GetComponent<diji::Camera>()->SetFollow(GetOwner());
}

void superMarioBros::Selector::Update()
{
    UpdateEdgePiecePreview();
}

void superMarioBros::Selector::SetFramePosition(const int frameX, const int frameY)
{
    SetSelectedSheet(false);
    m_SpriteRenderComp->SetTexture(m_TilesSelectionSheet);
    m_EdgePreviewCell.reset();
    m_SpriteRenderComp->SetStartingFrame(frameX, frameY);
    m_SpriteRenderComp->UpdateFrame();
    m_CurrentFramePos.x = frameX;
    m_CurrentFramePos.y = frameY;

    m_TemplateSpriteRenderComp->SetStartingFrame(frameX, frameY);
    m_TemplateSpriteRenderComp->UpdateFrame();
    RefreshCoverModeBadge();
}

void superMarioBros::Selector::ActivateBackgroundTexture() const
{
    m_TextureGO->SetActive(true);
}

void superMarioBros::Selector::DeactivateBackgroundTexture() const
{
    m_TextureGO->SetActive(false);
}

void superMarioBros::Selector::TryPlaceItem()
{
    const sf::Vector2f& pos = m_TransformCompPtr->GetWorldPosition();
    const int row = static_cast<int>(pos.y - 25.0f) / 50;
    const int col = static_cast<int>(pos.x - 25.0f) / 50;

    if (IsMarkerToolSelected())
    {
        TryPlaceMarker(sf::Vector2i{ col, row });
        return;
    }

    const TileId itemTileId = GetSelectedTileId();
    if (itemTileId == tileIds::NONE)
    {
        ShowRefusal("Pick something from the Blocks or Enemies menu first");
        return;
    }

    const GridPos gridPos{ .row= row, .col= col };
    if (itemTileId == tileIds::HARD_TOOL)
    {
        ToggleHardEnemy(gridPos);
        return;
    }

    if (itemTileId == tileIds::CHECK_POINT)
    {
        TryPlaceCheckPoint(gridPos);
        return;
    }

    if (m_IsEnemySelected)
    {
        PlaceEnemy(itemTileId, gridPos);
        return;
    }

    if (IsPlatformTile(itemTileId))
    {
        if (LevelEditorManager::GetInstance().GetLevelInfoAtPos(col, row) != itemTileId)
        {
            TryDeletePlacedItem(gridPos);
            CreateItemAtGridPos(itemTileId, gridPos);
        }

        BeginPlatformEdit(row, col);
        return;
    }

    if (tileIds::IsFireBarTool(itemTileId))
    {
        PlaceFireBarAt(itemTileId, gridPos);
        BeginFireBarEdit(gridPos);
        return;
    }

    if (itemTileId == tileIds::EMPTY)
    {
        DeleteItemAt(gridPos);
        return;
    }

    if (IsBackgroundCoverSelected())
    {
        LevelEditorManager::GetInstance().SetBackgroundCover(sf::Vector2i{ col, row }, itemTileId);
        ReloadBackground();
        return;
    }
    
    if (HandleSpecialItems(itemTileId, gridPos))
        return;

    CreateItemAtGridPos(itemTileId, gridPos);
}

void superMarioBros::Selector::DeleteHoveredItem()
{
    const sf::Vector2f& pos = m_TransformCompPtr->GetWorldPosition();
    const int row = static_cast<int>(pos.y - 25.0f) / 50;
    const int col = static_cast<int>(pos.x - 25.0f) / 50;

    DeleteItemAt(GridPos{ .row= row, .col= col });
}

void superMarioBros::Selector::TryHoldPlaceItem()
{
    if (m_IsHolding == false && IsMarkerToolSelected())
    {
        LevelEditorManager::GetInstance().CancelPendingWarp();
        LevelEditorManager::GetInstance().CancelPendingMazeLoop();
        LevelEditorManager::GetInstance().CancelPendingCastleWall();
        return;
    }

    if (m_IsHolding == false && GetSelectedTileId() == tileIds::NONE)
    {
        ShowRefusal("Pick something from the Blocks or Enemies menu first");
        return;
    }

    if (m_IsHolding == false && GetSelectedTileId() == tileIds::CHECK_POINT)
    {
        ShowRefusal("Check points are placed one at a time");
        return;
    }

    m_IsHolding = m_IsHolding == false;
    if (m_IsHolding)
    {
        m_StartingPos = m_TransformCompPtr->GetWorldPosition();
        m_StartingRow = static_cast<int>(m_StartingPos.y - 25.0f) / 50;
        m_StartingCol = static_cast<int>(m_StartingPos.x - 25.0f) / 50;
        m_PreviewItemsMap[{ .row= m_StartingRow, .col= m_StartingCol }]= diji::SceneManager::GetInstance().SpawnGameObject("X_PreviewTexture", GetPreviewTemplate(), m_StartingPos + GetPreviewOffset());
        return;
    }

    const TileId itemTileId = GetSelectedTileId();
    const TileInfo* itemInfo = GameData::GetInstance().FindTileInfo(itemTileId);
    const bool isEditorTool = itemInfo != nullptr && itemInfo->builder == TileBuilder::EditorTool;
    const bool isBackgroundCover = IsBackgroundCoverSelected();
    int cols = 0;
    std::vector<GridPos> piranhaPlantCells;
    std::unordered_set<int> platformRows;

    for (auto& [gridPos, preview] : m_PreviewItemsMap)
    {
        preview->Destroy();

        if (itemTileId == tileIds::PIRANHA_PLANT)
        {
            piranhaPlantCells.push_back(gridPos);
            continue;
        }

        if (isEditorTool)
        {
            HandleSpecialItems(itemTileId, gridPos, false);
            continue;
        }

        if (isBackgroundCover)
        {
            LevelEditorManager::GetInstance().SetBackgroundCover(sf::Vector2i{ gridPos.col, gridPos.row }, itemTileId);
            continue;
        }

        TryDeletePlacedItem(gridPos);

        const TileId previousTileId = LevelEditorManager::GetInstance().GetLevelInfoAtPos(gridPos.col, gridPos.row);
        if (IsPlatformTile(itemTileId) || IsPlatformTile(previousTileId))
            platformRows.insert(gridPos.row);

        if (itemTileId == tileIds::EMPTY && IsPlatformTile(previousTileId))
            ClearPlatformRunTiles(gridPos.row, gridPos.col);

        cols = LevelEditorManager::GetInstance().SetTileAtPosition(gridPos.col, gridPos.row, itemTileId);
        for (const diji::GameObject* placedObject : GameManager::GetInstance().PlaceNewItem(gridPos.col, gridPos.row, itemTileId))
        {
            m_PlacedItemsMap[gridPos].insert(placedObject);
            if (m_IsEnemySelected)
                PrepareEnemyForEditing(placedObject);
        }

        HandleCreatingSpecialBlocks(itemTileId, gridPos);
    }

    m_PreviewItemsMap.clear();

    if (isEditorTool)
        return;

    if (isBackgroundCover)
    {
        ReloadBackground();
        return;
    }

    for (const int row : platformRows)
        RebuildPlatformRow(row);

    if (IsPlatformTile(itemTileId))
    {
        const sf::Vector2f& pos = m_TransformCompPtr->GetWorldPosition();
        BeginPlatformEdit(static_cast<int>(pos.y - 25.0f) / 50, static_cast<int>(pos.x - 25.0f) / 50);
    }

    if (itemTileId == tileIds::PIRANHA_PLANT)
    {
        std::unordered_set<GridPos, GridPosHasher> pipeTops;
        for (const GridPos& cell : piranhaPlantCells)
        {
            const std::optional<GridPos> pipeTop = GetPipeTopLeft(cell);
            if (pipeTop.has_value() && pipeTops.insert(pipeTop.value()).second)
                TryPlacePiranhaPlant(pipeTop.value());
        }

        if (pipeTops.empty())
            ShowRefusal("Piranha plants can only be placed on a vertical pipe");
        return;
    }

    m_BackgroundHandlerRef->TempReload(cols, LevelEditorManager::GetInstance().GetLevelInfo());
}

void superMarioBros::Selector::UpdatePreviewItems()
{
    if (m_IsHolding == false)
        return;
    
    const sf::Vector2f currentPos = m_TransformCompPtr->GetWorldPosition();

    const int currentRow = static_cast<int>(currentPos.y - 25.0f) / 50;
    const int currentCol = static_cast<int>(currentPos.x - 25.0f) / 50;

    const int minRow = std::min(m_StartingRow, currentRow);
    const int maxRow = std::max(m_StartingRow, currentRow);
    const int minCol = std::min(m_StartingCol, currentCol);
    const int maxCol = std::max(m_StartingCol, currentCol);

    for (auto it = m_PreviewItemsMap.begin(); it != m_PreviewItemsMap.end();)
    {
        const auto& [row, col] = it->first;
        const bool inside = row >= minRow && row <= maxRow && col >= minCol && col <= maxCol;
        if (inside == false)
        {
            it->second->Destroy();
            it = m_PreviewItemsMap.erase(it);
        }
        else
        {
            ++it;
        }
    }

    for (int row = minRow; row <= maxRow; ++row)
    {
        for (int col = minCol; col <= maxCol; ++col)
        {
            const GridPos cell{ .row= row, .col= col};
            if (m_PreviewItemsMap.contains(cell))
                continue;

            const sf::Vector2f worldPos{ col * 50.0f + 25.0f, row * 50.0f + 25.0f };
            m_PreviewItemsMap[cell]= diji::SceneManager::GetInstance().SpawnGameObject("X_PreviewTexture", GetPreviewTemplate(), worldPos + GetPreviewOffset());
        }
    }

    for (const auto val : m_PreviewItemsMap | std::views::values)
    {
        const auto& sprite = val->GetComponent<diji::SpriteRenderComponent>();
        sprite->SetStartingFrame(m_CurrentFramePos.x, m_CurrentFramePos.y);
        sprite->UpdateFrame();
    }
}

void superMarioBros::Selector::EnablePreview() const
{
    m_TextureGO->SetActive(true);
}

void superMarioBros::Selector::DisablePreview() const
{
    m_TextureGO->SetActive(false);
}

sf::Vector2i superMarioBros::Selector::GetGridPosFromTileId(const TileId itemTileId) const
{
    const TileInfo* tile = GameData::GetInstance().FindTileInfo(itemTileId);
    if (tile == nullptr || tile->paletteSheet != PaletteSheet::Tiles || tile->paletteCells.empty())
        return sf::Vector2i{ -1, -1 };

    return tile->paletteCells.front();
}

void superMarioBros::Selector::SelectEnemy(const sf::Vector2i& frame)
{
    const auto it = m_EnemyGridToTileIdMap.find(frame);
    if (it == m_EnemyGridToTileIdMap.end())
        throw std::runtime_error("Invalid enemy selected at grid position: " + std::to_string(frame.x) + ", " + std::to_string(frame.y));

    SetSelectedSheet(true);
    m_SelectedEnemyTileId = it->second;
    m_CurrentFramePos = frame;

    m_SpriteRenderComp->SetStartingFrame(frame.x, frame.y);
    m_SpriteRenderComp->UpdateFrame();
    m_EnemyTemplateSpriteRenderComp->SetStartingFrame(frame.x, frame.y);
    m_EnemyTemplateSpriteRenderComp->UpdateFrame();

    m_TextureGO->GetRootComponent()->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + GetPreviewOffset());
}

void superMarioBros::Selector::SelectItemFromTileId(const TileId itemTileId)
{
    const TileInfo* tile = GameData::GetInstance().FindTileInfo(itemTileId);
    if (tile != nullptr && tile->paletteSheet == PaletteSheet::Enemies && tile->paletteCells.empty() == false)
    {
        SelectEnemy(tile->paletteCells.front());
        return;
    }

    const sf::Vector2i frame = GetGridPosFromTileId(itemTileId);
    SetFramePosition(frame.x, frame.y);
}

superMarioBros::TileId superMarioBros::Selector::GetSelectedTileId() const
{
    if (m_IsEnemySelected)
        return m_SelectedEnemyTileId;

    const auto it = m_GridToTileIdMap.find(m_CurrentFramePos);
    return it != m_GridToTileIdMap.end() ? it->second : tileIds::NONE;
}

const diji::GameObject* superMarioBros::Selector::GetPreviewTemplate() const
{
    return m_IsEnemySelected ? m_EnemyTemplateUPtr.get() : m_ItemTemplateUPtr.get();
}

sf::Vector2f superMarioBros::Selector::GetPreviewOffset() const
{
    const TileInfo* tile = GameData::GetInstance().FindTileInfo(GetSelectedTileId());
    if (tile != nullptr && tile->hasHalfTileOffset)
        return ENEMY_OFFSET;

    return sf::Vector2f{ 0.0f, 0.0f };
}

void superMarioBros::Selector::SetSelectedSheet(const bool isEnemySheet)
{
    if (m_IsEnemySelected == isEnemySheet) return;

    m_IsEnemySelected = isEnemySheet;
    m_SpriteRenderComp->SetTexture(isEnemySheet ? m_EnemiesSelectionSheet : m_TilesSelectionSheet);
    m_EdgePreviewCell.reset();

    if (isEnemySheet == false)
        m_TextureGO->GetRootComponent()->SetWorldPosition(m_TransformCompPtr->GetWorldPosition());

    RefreshCoverModeBadge();
}

void superMarioBros::Selector::ApplyTheme(const AreaTheme theme)
{
    m_TilesSelectionSheet = WorldBuilder::GetThemedTexture(TILES_SELECTION_SHEET, theme);
    m_EnemiesSelectionSheet = WorldBuilder::GetThemedTexture(ENEMIES_SELECTION_SHEET, theme);
    m_TilesSheet = WorldBuilder::GetThemedTexture(TILES_SHEET, theme);
    m_EdgePreviewCell.reset();
    if (m_SpriteRenderComp != nullptr)
        m_SpriteRenderComp->SetTexture(m_IsEnemySelected ? m_EnemiesSelectionSheet : m_TilesSelectionSheet);
}

void superMarioBros::Selector::UpdateEdgePiecePreview()
{
    if (m_SpriteRenderComp == nullptr || m_TransformCompPtr == nullptr)
        return;

    std::optional<sf::Vector2i> edgeCell;
    if (m_IsEnemySelected == false)
    {
        const TileInfo* tile = GameData::GetInstance().FindTileInfo(GetSelectedTileId());
        if (tile != nullptr && tile->rowEdgeCells.has_value())
        {
            const sf::Vector2f cursorPos = m_TransformCompPtr->GetWorldPosition();
            const int row = static_cast<int>(cursorPos.y - 25.0f) / 50;
            const int col = static_cast<int>(cursorPos.x - 25.0f) / 50;

            const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
            const bool hasSameLeft = levelEditorManager.GetLevelInfoAtPos(col - 1, row) == tile->id;
            const bool hasSameRight = levelEditorManager.GetLevelInfoAtPos(col + 1, row) == tile->id;
            edgeCell = BackgroundHandler::PickRowEdgeCell(tile->rowEdgeCells.value(), hasSameLeft, hasSameRight);
        }
        else if (tile != nullptr && tile->topCell.has_value())
        {
            const sf::Vector2f cursorPos = m_TransformCompPtr->GetWorldPosition();
            const int row = static_cast<int>(cursorPos.y - 25.0f) / 50;
            const int col = static_cast<int>(cursorPos.x - 25.0f) / 50;

            const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
            const bool isBelowTopTile = levelEditorManager.GetLevelInfoAtPos(col, row - 1) == tile->topCellBelow;
            const bool isContinuingAbove = levelEditorManager.GetLevelInfoAtPos(col, row - 2) == tile->id;
            if (isBelowTopTile && isContinuingAbove == false)
                edgeCell = tile->topCell.value();
        }
    }

    if (edgeCell == m_EdgePreviewCell)
        return;

    m_EdgePreviewCell = edgeCell;
    if (edgeCell.has_value())
    {
        m_SpriteRenderComp->SetTexture(m_TilesSheet);
        m_SpriteRenderComp->SetStartingFrame(edgeCell->x, edgeCell->y);
    }
    else
    {
        m_SpriteRenderComp->SetTexture(m_IsEnemySelected ? m_EnemiesSelectionSheet : m_TilesSelectionSheet);
        m_SpriteRenderComp->SetStartingFrame(m_CurrentFramePos.x, m_CurrentFramePos.y);
    }

    m_SpriteRenderComp->UpdateFrame();
}

void superMarioBros::Selector::PrepareEnemyForEditing(const diji::GameObject* enemy)
{
    auto* enemyComp = enemy->GetComponent<BaseEnemy>();
    if (enemyComp == nullptr) return;

    enemyComp->SetActive(true);
    enemyComp->Pause();
}

void superMarioBros::Selector::CreateBackgroundTexture()
{
    auto texture = std::make_unique<diji::GameObject>();
    const auto& sprite = texture->AddComponent<diji::SpriteRenderComponent>(TILES_SELECTION_SHEET);
    sprite->SetFrameSize(sf::Vector2i{ 50, 50 });
    sprite->SetTotalAnimationFrames(1);
    sprite->Pause();

    m_TextureGO = diji::SceneManager::GetInstance().SpawnGameObject("X_SelectorTexture", std::move(texture), sf::Vector2f{ 0.0f, 0.0f });
    m_TextureGO->AttachToObject(GetOwner(), false);

    m_SpriteRenderComp = m_TextureGO->GetComponent<diji::SpriteRenderComponent>();
    m_TextureGO->SetActive(false);
    m_TextureGO->SetRenderLayer(2);
}

void superMarioBros::Selector::CreateCoverModeBadge()
{
    auto badge = std::make_unique<diji::GameObject>();
    const auto& sprite = badge->AddComponent<diji::SpriteRenderComponent>(GameData::GetInstance().GetEditorData().coverModeBadgeSheet);
    sprite->SetFrameSize(sf::Vector2i{ 50, 50 });
    sprite->SetTotalAnimationFrames(1);
    sprite->Pause();

    diji::GameObject* badgeObject = diji::SceneManager::GetInstance().SpawnGameObject("X_SelectorCoverModeBadge", std::move(badge), sf::Vector2f{ 0.0f, 0.0f });
    badgeObject->AttachToObject(m_TextureGO, false);
    badgeObject->SetRenderLayer(3);
    m_CoverModeBadgeSpriteComp = badgeObject->GetComponent<diji::SpriteRenderComponent>();
    RefreshCoverModeBadge();
}

void superMarioBros::Selector::RefreshCoverModeBadge() const
{
    if (m_CoverModeBadgeSpriteComp == nullptr)
        return;

    const TileInfo* tile = GameData::GetInstance().FindTileInfo(GetSelectedTileId());
    const bool isCoverSelected = m_IsEnemySelected == false && tile != nullptr && tile->isCover;
    const bool isBackgroundOnly = LevelEditorManager::GetInstance().GetCoverMode() == CoverMode::BackgroundOnly;
    const sf::Vector2i frame = isCoverSelected == false ? NO_COVER_BADGE_FRAME : isBackgroundOnly ? COVER_BACKGROUND_BADGE_FRAME : COVER_EVERYTHING_BADGE_FRAME;
    m_CoverModeBadgeSpriteComp->SetStartingFrame(frame.x, frame.y);
    m_CoverModeBadgeSpriteComp->UpdateFrame();
}

bool superMarioBros::Selector::IsBackgroundCoverSelected() const
{
    if (m_IsEnemySelected || LevelEditorManager::GetInstance().GetCoverMode() != CoverMode::BackgroundOnly)
        return false;

    const TileInfo* tile = GameData::GetInstance().FindTileInfo(GetSelectedTileId());
    return tile != nullptr && tile->isCover;
}

bool superMarioBros::Selector::HandleSpecialItems(const TileId item, const GridPos& gridPos, const bool isSinglePlacement)
{
    if (tileIds::IsFireBarTool(item))
    {
        PlaceFireBarAt(item, gridPos);
        return true;
    }

    if (item == tileIds::HARD_TOOL)
    {
        LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
        if (IsEnemyTile(levelEditorManager.GetLevelInfoAtPos(gridPos.col, gridPos.row)))
            levelEditorManager.SetHardEnemy(sf::Vector2i{ gridPos.col, gridPos.row }, true);
        return true;
    }

    const GameData& gameData = GameData::GetInstance();
    const TileInfo& itemInfo = gameData.GetTileInfo(item);

    if (itemInfo.editorOverlayCells.empty() == false)
    {
        TryDeletePlacedItem(gridPos);
        CreateItemAtGridPos(item, gridPos);
        HandleCreatingSpecialBlocks(item, gridPos);
        return true;
    }

    if (itemInfo.toolItem == BlockItem::None)
        return false;

    const bool isEditorTool = itemInfo.builder == TileBuilder::EditorTool;
    if (m_PlacedItemsMap[gridPos].empty())
    {
        if (isEditorTool && isSinglePlacement)
            ShowRefusal("Item tools can only be placed on a block");
        return isEditorTool;
    }

    const TileInfo& currentInfo = gameData.GetTileInfo(LevelEditorManager::GetInstance().GetLevelInfoAtPos(gridPos.col, gridPos.row));
    if (currentInfo.acceptsItemTools == false)
    {
        if (isEditorTool && isSinglePlacement)
            ShowRefusal("This block can't hold an item");
        return isEditorTool;
    }

    const std::optional<TileId> target = gameData.FindItemBlockTileId(currentInfo.builder, itemInfo.toolItem);
    if (target.has_value() == false)
    {
        if (isEditorTool && isSinglePlacement)
            ShowRefusal("This block can't hold that item");
        return isEditorTool;
    }

    TryDeletePlacedItem(gridPos);
    CreateItemAtGridPos(target.value(), gridPos);
    HandleCreatingSpecialBlocks(target.value(), gridPos);

    const bool isVineBlock = target.value() == tileIds::BRICK_VINE || target.value() == tileIds::LUCKY_BLOCK_VINE;
    if (isVineBlock && isSinglePlacement)
        TryPlaceWarpEntrance(sf::Vector2i{ gridPos.col, gridPos.row }, target.value());

    return true;
}

void superMarioBros::Selector::CreateItemAtGridPos(const TileId itemTileId, const GridPos& gridPos)
{
    const TileId previousTileId = LevelEditorManager::GetInstance().GetLevelInfoAtPos(gridPos.col, gridPos.row);
    if (itemTileId == tileIds::EMPTY && IsPlatformTile(previousTileId))
        ClearPlatformRunTiles(gridPos.row, gridPos.col);

    const int cols = LevelEditorManager::GetInstance().SetTileAtPosition(gridPos.col, gridPos.row, itemTileId);
    for (const diji::GameObject* placedObject : GameManager::GetInstance().PlaceNewItem(gridPos.col, gridPos.row, itemTileId))
        m_PlacedItemsMap[gridPos].insert(placedObject);

    if (IsPlatformTile(previousTileId) || IsPlatformTile(itemTileId))
        RebuildPlatformRow(gridPos.row);

    m_BackgroundHandlerRef->TempReload(cols, LevelEditorManager::GetInstance().GetLevelInfo()); //todo: fix this  function
}

void superMarioBros::Selector::CreateAllSpecialBlocks()
{
    const auto& levelInfo = LevelEditorManager::GetInstance().GetLevelInfo();
    m_PlacedItemsMap = std::unordered_map<GridPos, std::unordered_set<const diji::GameObject*>, GridPosHasher>();
    m_PlacedFireBarsMap.clear();
    m_PlatformRunsMap.clear();
    m_EditingPlatform.reset();
    m_EditingFireBar.reset();
    m_FireBarBeforeEdit.reset();

    if (levelInfo.empty())
        return;

    const bool isPlayTesting = LevelEditorManager::GetInstance().IsPlayTesting();
    const int cols = static_cast<int>(levelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
    for (int index = 0; index < static_cast<int>(levelInfo.size()); ++index)
    {
        const TileId item = levelInfo[index];

        if (item == tileIds::EMPTY || IsPlatformTile(item))
            continue;

        const int row = index / cols;
        const int col = index % cols;
        const GridPos gridPos = { .row = row, .col = col };
        if (isPlayTesting && LevelEditorManager::GetInstance().GetCurrentMapInfo().hardMode == false && LevelEditorManager::GetInstance().IsHardEnemy(sf::Vector2i{ col, row }))
            continue;

        CreateItemAtGridPos(item, { .row = row, .col = col });
        if (isPlayTesting == false)
            HandleCreatingSpecialBlocks(item, gridPos);
    }

    BuildAllPlatforms();

    for (const FireBarInfo& fireBar : LevelEditorManager::GetInstance().GetCurrentMapInfo().fireBars)
        m_PlacedFireBarsMap[GridPos{ .row = fireBar.cell.y, .col = fireBar.cell.x }] = GameManager::GetInstance().PlaceFireBar(fireBar);

    if (isPlayTesting)
        return;

    for (const auto& placedObjects : m_PlacedItemsMap | std::views::values)
    {
        for (const diji::GameObject* placedObject : placedObjects)
            PrepareEnemyForEditing(placedObject);
    }
}

void superMarioBros::Selector::TryDeletePlacedItem(const GridPos& gridPos)
{
    if (m_PlacedItemsMap[gridPos].empty() == false)
    {
        for (const auto& gameObject : m_PlacedItemsMap[gridPos])
        {
            GameManager::GetInstance().RemoveEnemyCollider(gameObject->GetComponent<diji::Collider>());
            gameObject->Destroy();
        }
        m_PlacedItemsMap.erase(gridPos);
    }
}

void superMarioBros::Selector::DeleteItemAt(const GridPos& gridPos)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const sf::Vector2i cell{ gridPos.col, gridPos.row };
    if (levelEditorManager.TryRemoveMarkerAt(cell))
        return;

    if (levelEditorManager.FindFireBarInfo(cell) != nullptr)
    {
        RemoveFireBarAt(gridPos);
        return;
    }

    if (levelEditorManager.IsHardEnemy(cell))
    {
        levelEditorManager.SetHardEnemy(cell, false);
        return;
    }

    const bool isEmptyCell = levelEditorManager.GetLevelInfoAtPos(gridPos.col, gridPos.row) == tileIds::EMPTY;
    const bool isBackgroundOnly = levelEditorManager.GetCoverMode() == CoverMode::BackgroundOnly;
    if ((isEmptyCell || isBackgroundOnly) && levelEditorManager.RemoveBackgroundCover(cell))
    {
        ReloadBackground();
        return;
    }

    if (levelEditorManager.GetLevelInfoAtPos(gridPos.col, gridPos.row) == tileIds::EMPTY && levelEditorManager.TryRemoveAreaMarkerAt(cell))
    {
        ReloadBackground();
        return;
    }

    TryDeletePlacedItem(gridPos);
    CreateItemAtGridPos(tileIds::EMPTY, gridPos);
}

void superMarioBros::Selector::ClearPlatformRunTiles(const int row, const int col) const
{
    const PlatformRun* run = FindPlatformRunAt(row, col);
    if (run == nullptr)
        return;

    for (int runCol = run->col; runCol < run->col + run->width; ++runCol)
        (void)LevelEditorManager::GetInstance().SetTileAtPosition(runCol, row, tileIds::EMPTY);
}

void superMarioBros::Selector::HandleCreatingSpecialBlocks(const TileId itemTileId, const GridPos& gridPos)
{
    const std::vector<sf::Vector2i>& overlayCells = GameData::GetInstance().GetTileInfo(itemTileId).editorOverlayCells;
    for (size_t index = 0; index < overlayCells.size(); ++index)
    {
        const auto& gameObject = diji::SceneManager::GetInstance().SpawnGameObject("X_PreviewTexture", m_ItemTemplateUPtr.get(), sf::Vector2f{ gridPos.col * 50 + 25.0f, gridPos.row * 50 + 25.0f });
        gameObject->SetRenderLayer(2 + static_cast<int>(index));
        const auto& sprite = gameObject->GetComponent<diji::SpriteRenderComponent>();
        sprite->SetStartingFrame(overlayCells[index].x, overlayCells[index].y);
        sprite->UpdateFrame();
        m_PlacedItemsMap[gridPos].insert(gameObject);
        GameManager::GetInstance().AttachToWorldObject(gameObject);
    }
}

void superMarioBros::Selector::TryPlaceCheckPoint(const GridPos& gridPos)
{
    if (LevelEditorManager::GetInstance().GetCurrentMapInfo().type != MapType::Level)
    {
        ShowRefusal("Check points can only be placed in levels");
        return;
    }

    RemoveAllCheckPoints();
    TryDeletePlacedItem(gridPos);
    CreateItemAtGridPos(tileIds::CHECK_POINT, gridPos);
    HandleCreatingSpecialBlocks(tileIds::CHECK_POINT, gridPos);
}

void superMarioBros::Selector::RemoveAllCheckPoints()
{
    const auto& levelInfo = LevelEditorManager::GetInstance().GetLevelInfo();
    if (levelInfo.empty())
        return;

    const int cols = static_cast<int>(levelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
    std::vector<GridPos> checkPointPositions;
    for (int index = 0; index < static_cast<int>(levelInfo.size()); ++index)
    {
        if (levelInfo[index] == tileIds::CHECK_POINT)
            checkPointPositions.push_back(GridPos{ .row = index / cols, .col = index % cols });
    }

    for (const GridPos& checkPointPos : checkPointPositions)
    {
        TryDeletePlacedItem(checkPointPos);
        CreateItemAtGridPos(tileIds::EMPTY, checkPointPos);
    }
}

void superMarioBros::Selector::PlaceEnemy(const TileId enemyTileId, const GridPos& gridPos)
{
    if (enemyTileId == tileIds::PIRANHA_PLANT)
    {
        if (const std::optional<GridPos> pipeTop = GetPipeTopLeft(gridPos))
            TryPlacePiranhaPlant(pipeTop.value());
        else
            ShowRefusal("Piranha plants can only be placed on a vertical pipe");
        return;
    }

    TryDeletePlacedItem(gridPos);
    CreateItemAtGridPos(enemyTileId, gridPos);

    for (const diji::GameObject* placedObject : m_PlacedItemsMap[gridPos])
        PrepareEnemyForEditing(placedObject);
}

void superMarioBros::Selector::TryPlacePiranhaPlant(const GridPos& gridPos)
{
    TryDeletePlacedItem(gridPos);
    CreateItemAtGridPos(tileIds::PIRANHA_PLANT, gridPos);

    for (const diji::GameObject* placedObject : m_PlacedItemsMap[gridPos])
        PrepareEnemyForEditing(placedObject);
}

std::optional<superMarioBros::Selector::GridPos> superMarioBros::Selector::GetPipeTopLeft(const GridPos& gridPos) const
{
    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    int col = gridPos.col;
    int row = gridPos.row;
    TileId tile = levelEditorManager.GetLevelInfoAtPos(col, row);

    if (tile == tileIds::PIPE_TOP_RIGHT || tile == tileIds::PIPE_MIDDLE_RIGHT)
    {
        --col;
        tile = levelEditorManager.GetLevelInfoAtPos(col, row);
    }

    while (tile == tileIds::PIPE_MIDDLE_LEFT && row > 0)
    {
        --row;
        tile = levelEditorManager.GetLevelInfoAtPos(col, row);
    }

    if (tile == tileIds::PIPE_TOP_LEFT || tile == tileIds::PIRANHA_PLANT)
        return GridPos{ .row = row, .col = col };

    return std::nullopt;
}

bool superMarioBros::Selector::IsMarkerToolSelected() const
{
    if (m_IsEnemySelected)
        return false;

    return IsMarkerToolFrame(m_CurrentFramePos);
}

bool superMarioBros::Selector::IsMarkerToolFrame(const sf::Vector2i& frame)
{
    return frame == START_TOOL_FRAME || frame == WARP_TOOL_FRAME || frame == ARRIVAL_TOOL_FRAME || frame == DROP_ZONE_TOOL_FRAME || frame == MAZE_LOOP_TOOL_FRAME || frame == CASTLE_WALL_TOOL_FRAME;
}

void superMarioBros::Selector::TryPlaceMarker(const sf::Vector2i& cell)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const TileId tile = levelEditorManager.GetLevelInfoAtPos(cell.x, cell.y);

    if (m_CurrentFramePos == START_TOOL_FRAME)
    {
        if (levelEditorManager.GetCurrentMapInfo().type == MapType::Bonus)
        {
            ShowRefusal("Bonus areas have no start, place the arrival instead");
            return;
        }

        levelEditorManager.SetStartCell(cell);
        return;
    }

    if (m_CurrentFramePos == WARP_TOOL_FRAME)
    {
        TryPlaceWarpEntrance(cell, tile);
        return;
    }

    if (m_CurrentFramePos == MAZE_LOOP_TOOL_FRAME)
    {
        TryPlaceMazeLoopMarker(cell);
        return;
    }

    if (m_CurrentFramePos == CASTLE_WALL_TOOL_FRAME)
    {
        TryPlaceCastleWall(cell.x);
        return;
    }

    if (m_CurrentFramePos == DROP_ZONE_TOOL_FRAME)
    {
        if (levelEditorManager.GetCurrentMapInfo().type == MapType::Bonus)
            levelEditorManager.SetDropZoneMarker(cell);
        else
            ShowRefusal("The drop zone marker can only be placed in bonus areas");
        return;
    }

    PlaceArrival(cell, tile);
}

void superMarioBros::Selector::TryPlaceCastleWall(const int column)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (levelEditorManager.IsCastleWallColumn(column))
    {
        ShowRefusal("This column is already part of a castle wall, delete that wall first");
        return;
    }

    if (levelEditorManager.GetPendingCastleWallColumn().has_value() == false)
    {
        levelEditorManager.BeginCastleWall(column);
        ShowMessage("Click the last column of the castle wall", GameData::GetInstance().GetEditorData().errorMessageDuration);
        return;
    }

    if (const std::string refusal = levelEditorManager.TryCompleteCastleWall(column); refusal.empty() == false)
    {
        ShowRefusal(refusal);
        return;
    }

    ReloadBackground();
}

void superMarioBros::Selector::ReloadBackground() const
{
    const std::vector<TileId>& levelInfo = LevelEditorManager::GetInstance().GetLevelInfo();
    const int cols = static_cast<int>(levelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
    m_BackgroundHandlerRef->TempReload(cols, levelInfo);
}

void superMarioBros::Selector::TryPlaceWarpEntrance(const sf::Vector2i& cell, const TileId tile)
{
    WarpEntrance entrance;
    switch (tile)
    {
    case tileIds::PIPE_TOP_LEFT:
        entrance = WarpEntrance{ .cell = cell, .direction = diji::Directions::Down };
        break;
    case tileIds::PIPE_TOP_RIGHT:
        entrance = WarpEntrance{ .cell = sf::Vector2i{ cell.x - 1, cell.y }, .direction = diji::Directions::Down };
        break;
    case tileIds::SIDE_PIPE_TOP_RIGHT:
        entrance = WarpEntrance{ .cell = cell, .direction = diji::Directions::Right };
        break;
    case tileIds::SIDE_PIPE_TOP_LEFT:
        entrance = WarpEntrance{ .cell = sf::Vector2i{ cell.x, cell.y - 1 }, .direction = diji::Directions::Right };
        break;
    case tileIds::BRICK_VINE:
    case tileIds::LUCKY_BLOCK_VINE:
        entrance = WarpEntrance{ .cell = cell, .direction = diji::Directions::Up };
        break;
    default:
        ShowRefusal("Warps start on a pipe top or a vine block");
        return;
    }

    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (levelEditorManager.GetCurrentMapInfo().type == MapType::Bonus)
    {
        if (entrance.direction == diji::Directions::Up)
        {
            ShowRefusal("Vine blocks can't be bonus area exits or warp zone pipes");
            return;
        }
    }

    if (entrance.direction == diji::Directions::Up && levelEditorManager.GetCurrentMapInfo().mazeLoops.empty() == false)
    {
        ShowRefusal("Vine warps can't be combined with repeat zones yet");
        return;
    }

    levelEditorManager.BeginWarp(entrance);
    m_SelectorControlsRef->OpenWarpTargetMenu();
}

void superMarioBros::Selector::PlaceArrival(const sf::Vector2i& cell, const TileId tile)
{
    WarpArrival arrival{ .cell = cell, .exitType = WarpExitType::Drop };
    if (tile == tileIds::PIPE_TOP_LEFT || tile == tileIds::PIRANHA_PLANT)
        arrival = WarpArrival{ .cell = cell, .exitType = WarpExitType::RiseFromPipe };
    else if (tile == tileIds::PIPE_TOP_RIGHT)
        arrival = WarpArrival{ .cell = sf::Vector2i{ cell.x - 1, cell.y }, .exitType = WarpExitType::RiseFromPipe };

    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (levelEditorManager.GetCurrentMapInfo().type != MapType::Level)
    {
        levelEditorManager.SetBonusAreaArrival(arrival);
        return;
    }

    if (levelEditorManager.IsWaitingForWarpReturn() == false)
    {
        ShowRefusal("Place a warp entrance and choose its target first");
        return;
    }

    if (levelEditorManager.GetCurrentMapInfo().mazeLoops.empty() == false)
    {
        ShowRefusal("Warps with a return point can't be combined with repeat zones yet");
        return;
    }

    levelEditorManager.CompleteWarp(arrival);
}

void superMarioBros::Selector::TryPlaceMazeLoopMarker(const sf::Vector2i& cell)
{
    const MapInfo& mapInfo = LevelEditorManager::GetInstance().GetCurrentMapInfo();
    if (mapInfo.type == MapType::Bonus)
    {
        ShowRefusal("Repeat zones can't be placed in bonus areas");
        return;
    }

    if (LevelData::HasReturningWarp(mapInfo))
    {
        ShowRefusal("Repeat zones can't be combined with warps that return (bonus areas or vines) yet");
        return;
    }

    for (size_t index = 0; index < mapInfo.mazeLoops.size(); ++index)
    {
        const std::vector<MazeLoopPathColumn>& path = mapInfo.mazeLoops[index].path;
        if (path.empty() == false && cell.x >= path.front().column && cell.x < path.back().column)
        {
            ShowRefusal(std::format("This column is on the path of repeat zone {}, delete that zone to redraw it", index + 1));
            return;
        }
    }

    m_MazeLoopPathSteps.clear();
    m_MazeLoopPathSteps.push_back(MazeLoopPathStep{ .cell = cell, .thickness = 1, .direction = diji::Directions::None });
    ApplyMazeLoopPathSteps();
    ShowMessage(MAZE_LOOP_PATH_HINT, GameData::GetInstance().GetEditorData().repeatZoneHintDuration);
}

bool superMarioBros::Selector::IsDrawingMazeLoopPath() const
{
    return m_MazeLoopPathSteps.empty() == false && LevelEditorManager::GetInstance().GetPendingMazeLoop().has_value();
}

void superMarioBros::Selector::MoveMazeLoopPath(const sf::Vector2f& direction)
{
    const bool isShiftHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::RShift);
    if (isShiftHeld && direction.y != 0.0f)
    {
        ResizeMazeLoopPathThickness(direction.y < 0.0f ? 1 : -1);
        return;
    }

    if (direction.x < 0.0f)
    {
        ShowRefusal("The path can't go left, Mario moves forward through a repeat zone (undo with Backspace or X)");
        return;
    }

    const MazeLoopPathStep& lastStep = m_MazeLoopPathSteps.back();
    const MazeLoopPathStep step
    {
        .cell = lastStep.cell + sf::Vector2i{ static_cast<int>(direction.x), static_cast<int>(direction.y) },
        .thickness = lastStep.thickness,
        .direction = diji::Helpers::VectorToDirection(direction)
    };

    if (step.cell.y - step.thickness + 1 < 0 || step.cell.y >= GameData::GetInstance().GetWorldData().maxLevelHeight)
    {
        ShowRefusal("The path can't leave the level");
        return;
    }

    if (step.cell.x != lastStep.cell.x)
    {
        if (step.cell.x >= GetEditorLevelWidth())
        {
            ShowRefusal("The path can't go past the level end");
            return;
        }

        if (const std::string refusal = GetMazeLoopPathStepRefusal(step.cell.x); refusal.empty() == false)
        {
            ShowRefusal(refusal);
            return;
        }
    }

    AddMazeLoopPathStep(step);
}

void superMarioBros::Selector::ResizeMazeLoopPathThickness(const int delta)
{
    if (IsDrawingMazeLoopPath() == false)
        return;

    MazeLoopPathStep step = m_MazeLoopPathSteps.back();
    step.thickness += delta;

    const int maxThickness = GameData::GetInstance().GetWorldData().maxLevelHeight;
    if (step.thickness < 1)
    {
        ShowRefusal("The path is already as thin as it gets (1 tile)");
        return;
    }

    if (step.thickness > maxThickness)
    {
        ShowRefusal(std::format("The path already covers all {} rows", maxThickness));
        return;
    }

    if (step.cell.y - step.thickness + 1 < 0)
    {
        ShowRefusal("The path grows upward and already reaches the top, move down to make it thicker");
        return;
    }

    AddMazeLoopPathStep(step);
}

void superMarioBros::Selector::UndoMazeLoopPathStep()
{
    if (m_MazeLoopPathSteps.size() <= 1)
    {
        ShowRefusal("Nothing to undo, press Escape or B to cancel the repeat zone");
        return;
    }

    m_MazeLoopPathSteps.pop_back();
    ApplyMazeLoopPathSteps();
}

void superMarioBros::Selector::AddMazeLoopPathStep(const MazeLoopPathStep& step)
{
    m_MazeLoopPathSteps.push_back(step);
    ApplyMazeLoopPathSteps();
}

void superMarioBros::Selector::ApplyMazeLoopPathSteps() const
{
    std::vector<MazeLoopPathColumn> path = BuildMazeLoopPath();
    const int repeatColumn = path.front().column;
    const int triggerColumn = path.back().column + 1;
    LevelEditorManager::GetInstance().SetPendingMazeLoop(MazeLoopInfo{ .triggerColumn = triggerColumn, .repeatColumn = repeatColumn, .path = std::move(path) });

    const MazeLoopPathStep& lastStep = m_MazeLoopPathSteps.back();
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ static_cast<float>(lastStep.cell.x) * tileSize + tileSize * 0.5f, static_cast<float>(lastStep.cell.y) * tileSize + tileSize * 0.5f });

    const sf::Vector2i arrowFrame = lastStep.direction == diji::Directions::None ? MAZE_LOOP_PATH_START_FRAME : GetPlatformArrowFrame(lastStep.direction) + sf::Vector2i{ 0, 1 };
    m_SpriteRenderComp->SetTexture(MAZE_LOOP_MARKERS_SHEET);
    m_SpriteRenderComp->SetStartingFrame(arrowFrame.x, arrowFrame.y);
    m_SpriteRenderComp->UpdateFrame();
}

void superMarioBros::Selector::ConfirmMazeLoopPath()
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const std::optional<MazeLoopInfo>& pendingMazeLoop = levelEditorManager.GetPendingMazeLoop();
    if (pendingMazeLoop.has_value() == false)
        return;

    if (const std::string refusal = GetMazeLoopCompleteRefusal(pendingMazeLoop.value()); refusal.empty() == false)
    {
        ShowRefusal(refusal);
        return;
    }

    m_MazeLoopPathSteps.clear();
    levelEditorManager.CompleteMazeLoop();
    EndMazeLoopPath();
}

void superMarioBros::Selector::CancelMazeLoopPath()
{
    m_MazeLoopPathSteps.clear();
    LevelEditorManager::GetInstance().CancelPendingMazeLoop();
    EndMazeLoopPath();
}

void superMarioBros::Selector::EndMazeLoopPath()
{
    m_EdgePreviewCell.reset();
    m_SpriteRenderComp->SetTexture(m_TilesSelectionSheet);
    m_SpriteRenderComp->SetStartingFrame(m_CurrentFramePos.x, m_CurrentFramePos.y);
    m_SpriteRenderComp->UpdateFrame();
}

std::vector<superMarioBros::MazeLoopPathColumn> superMarioBros::Selector::BuildMazeLoopPath() const
{
    std::vector<MazeLoopPathColumn> path;
    for (size_t index = 0; index < m_MazeLoopPathSteps.size(); ++index)
    {
        if (index + 1 < m_MazeLoopPathSteps.size() && m_MazeLoopPathSteps[index + 1].cell == m_MazeLoopPathSteps[index].cell)
            continue;

        const MazeLoopPathStep& step = m_MazeLoopPathSteps[index];
        const int firstRow = step.cell.y - step.thickness + 1;
        if (path.empty() || path.back().column != step.cell.x)
        {
            path.push_back(MazeLoopPathColumn{ .column = step.cell.x, .firstRow = firstRow, .lastRow = step.cell.y });
            continue;
        }

        path.back().firstRow = std::min(path.back().firstRow, firstRow);
        path.back().lastRow = std::max(path.back().lastRow, step.cell.y);
    }

    return path;
}

int superMarioBros::Selector::GetEditorLevelWidth()
{
    return static_cast<int>(LevelEditorManager::GetInstance().GetLevelInfo().size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
}

std::string superMarioBros::Selector::GetMazeLoopPathStepRefusal(const int column)
{
    const std::vector<MazeLoopInfo>& mazeLoops = LevelEditorManager::GetInstance().GetCurrentMapInfo().mazeLoops;
    for (size_t index = 0; index < mazeLoops.size(); ++index)
    {
        const std::vector<MazeLoopPathColumn>& path = mazeLoops[index].path;
        if (path.empty() == false && column > path.front().column && column <= path.back().column)
            return std::format("The path can't cross into the path of repeat zone {}", index + 1);
    }

    return {};
}

std::string superMarioBros::Selector::GetMazeLoopCompleteRefusal(const MazeLoopInfo& mazeLoopInfo)
{
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const float viewWidth = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView().getSize().x;
    const int minimumColumns = static_cast<int>(std::ceil(viewWidth / tileSize));
    const int pathColumns = mazeLoopInfo.triggerColumn - mazeLoopInfo.repeatColumn;
    if (pathColumns < minimumColumns)
        return std::format("The path must span at least {} columns (one screen), it spans {}", minimumColumns, pathColumns);

    if (mazeLoopInfo.triggerColumn >= GetEditorLevelWidth())
        return "The level must continue at least one column after the path end";

    const auto isInRepeatZone = [&mazeLoopInfo](const int column) { return column >= mazeLoopInfo.repeatColumn && column < mazeLoopInfo.triggerColumn; };
    const bool isSplittingBalanceLift = std::ranges::any_of(LevelEditorManager::GetInstance().GetCurrentMapInfo().balanceLifts, [&isInRepeatZone](const BalanceLiftInfo& balanceLift)
    {
        return isInRepeatZone(balanceLift.left.x) != isInRepeatZone(balanceLift.right.x);
    });

    return isSplittingBalanceLift ? "The repeated section can't split a balance lift pair" : "";
}

void superMarioBros::Selector::CreateRefusalText()
{
    const EditorData& editorData = GameData::GetInstance().GetEditorData();

    auto go = std::make_unique<diji::GameObject>();
    go->AddComponent<diji::TextComp>("", MARKER_FONT, sf::Color::White, true)->GetText().setCharacterSize(editorData.refusalTextSize);
    go->AddComponent<diji::Render>();

    const sf::Vector2f position{ static_cast<float>(window::VIEWPORT.x) * 0.5f, static_cast<float>(window::VIEWPORT.y) * editorData.refusalTextViewportY };
    m_RefusalText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_SelectorRefusalText", std::move(go), position);
    m_RefusalText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_SelectorRefusalPanel")->AddTarget(m_RefusalText);
}

void superMarioBros::Selector::ShowRefusal(const std::string& message)
{
    ShowMessage(message, GameData::GetInstance().GetEditorData().errorMessageDuration);
}

void superMarioBros::Selector::ShowMessage(const std::string& message, const float duration)
{
    m_RefusalText->GetComponent<diji::TextComp>()->GetText().setString(message);
    m_RefusalText->SetActive(true);

    diji::TimerManager::GetInstance().ClearTimer(m_RefusalTimerHandle);
    m_RefusalTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_RefusalText->SetActive(false);
    }, duration);
}

void superMarioBros::Selector::RefreshMarkers()
{
    for (const diji::GameObject* marker : m_MarkerObjects)
        marker->Destroy();

    m_MarkerObjects.clear();

    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (levelEditorManager.IsPlayTesting())
        return;

    const MapInfo& mapInfo = levelEditorManager.GetCurrentMapInfo();

    if (mapInfo.start.has_value())
        SpawnMarker(mapInfo.start.value(), START_TOOL_FRAME);

    if (mapInfo.exit.has_value())
        SpawnMarker(mapInfo.exit->cell, WARP_TOOL_FRAME);

    if (mapInfo.arrival.has_value())
        SpawnMarker(mapInfo.arrival->cell, ARRIVAL_TOOL_FRAME);

    if (mapInfo.dropZoneMarker.has_value())
        SpawnMarker(mapInfo.dropZoneMarker.value(), DROP_ZONE_TOOL_FRAME);

    for (const sf::Vector2i& hardEnemy : mapInfo.hardEnemies)
        SpawnMarker(hardEnemy, sf::Vector2i{ 0, 0 }, m_HardEnemyBadgeTemplateUPtr.get());

    for (const WarpInfo& warp : mapInfo.warps)
    {
        SpawnMarker(warp.entrance.cell, WARP_TOOL_FRAME);
        if (warp.returnPoint.has_value())
            SpawnMarker(warp.returnPoint->cell, ARRIVAL_TOOL_FRAME);
    }

    if (levelEditorManager.GetPendingWarp().has_value())
        SpawnMarker(levelEditorManager.GetPendingWarp()->entrance.cell, WARP_TOOL_FRAME);

    if (levelEditorManager.GetPendingCastleWallColumn().has_value())
        SpawnMarker(sf::Vector2i{ levelEditorManager.GetPendingCastleWallColumn().value(), GameData::GetInstance().GetWorldData().castleWallTopRow }, CASTLE_WALL_TOOL_FRAME);

    for (const PlatformInfo& platform : mapInfo.platforms)
    {
        if (m_EditingPlatform.has_value() && m_EditingPlatform->cell == platform.cell)
            continue;

        SpawnPlatformMarkers(platform);
    }

    if (m_EditingPlatform.has_value())
        SpawnPlatformMarkers(m_EditingPlatform.value());

    for (size_t index = 0; index < mapInfo.mazeLoops.size(); ++index)
        SpawnMazeLoopMarkers(mapInfo.mazeLoops[index], static_cast<int>(index) + 1);

    if (levelEditorManager.GetPendingMazeLoop().has_value())
        SpawnMazeLoopMarkers(levelEditorManager.GetPendingMazeLoop().value(), static_cast<int>(mapInfo.mazeLoops.size()) + 1);
}

void superMarioBros::Selector::SpawnMarker(const sf::Vector2i& cell, const sf::Vector2i& frame)
{
    SpawnMarker(cell, frame, m_ItemTemplateUPtr.get());
}

void superMarioBros::Selector::SpawnMarker(const sf::Vector2i& cell, const sf::Vector2i& frame, const diji::GameObject* markerTemplate)
{
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const sf::Vector2f position{ static_cast<float>(cell.x) * tileSize + tileSize * 0.5f, static_cast<float>(cell.y) * tileSize + tileSize * 0.5f };

    const auto& marker = diji::SceneManager::GetInstance().SpawnGameObject("X_MarkerTexture", markerTemplate, position);
    marker->SetRenderLayer(GameData::GetInstance().GetEditorData().markerRenderLayer);

    const auto& sprite = marker->GetComponent<diji::SpriteRenderComponent>();
    sprite->SetStartingFrame(frame.x, frame.y);
    sprite->UpdateFrame();

    m_MarkerObjects.push_back(marker);
}

void superMarioBros::Selector::OnPlayTestToggled(bool)
{
    RefreshMarkers();
}

void superMarioBros::Selector::BuildPaletteMaps()
{
    m_GridToTileIdMap.clear();
    m_EnemyGridToTileIdMap.clear();

    for (const TileInfo& tile : GameData::GetInstance().GetTiles() | std::views::values)
    {
        auto& paletteMap = tile.paletteSheet == PaletteSheet::Enemies ? m_EnemyGridToTileIdMap : m_GridToTileIdMap;
        for (const sf::Vector2i& cell : tile.paletteCells)
        {
            if (paletteMap.emplace(cell, tile.id).second == false)
                throw std::runtime_error("Palette cell of tile '" + tile.name + "' is already used by another tile in tiles.json.");
        }
    }
}

void superMarioBros::Selector::SelectArrivalTool()
{
    SetFramePosition(ARRIVAL_TOOL_FRAME.x, ARRIVAL_TOOL_FRAME.y);
}

void superMarioBros::Selector::SpawnPlatformMarkers(const PlatformInfo& platformInfo)
{
    if (platformInfo.direction == diji::Directions::None)
        return;

    SpawnMarker(platformInfo.cell, GetPlatformArrowFrame(platformInfo.direction), m_PlatformArrowTemplateUPtr.get());

    if (platformInfo.range > 0)
        SpawnMarker(platformInfo.cell + diji::Helpers::DirectionToVector<int>(platformInfo.direction) * platformInfo.range, PLATFORM_END_MARKER_FRAME, m_PlatformArrowTemplateUPtr.get());
}

void superMarioBros::Selector::SpawnMarkerText(const sf::Vector2i& cell, const std::string& text)
{
    const GameData& gameData = GameData::GetInstance();
    const float tileSize = gameData.GetWorldData().tileSize;
    const sf::Vector2f center{ static_cast<float>(cell.x) * tileSize + tileSize * 0.5f, static_cast<float>(cell.y) * tileSize + tileSize * 0.5f };
    const unsigned int characterSize = gameData.GetEditorData().repeatZoneTextSize;

    std::vector<std::string> lines;
    for (const auto line : std::views::split(text, '\n'))
        lines.emplace_back(line.begin(), line.end());

    diji::Panel* markerPanel = MarioHelpers::SpawnWorldPanel("X_MarkerTextPanel", center, gameData.GetEditorData().markerRenderLayer - 1);
    m_MarkerObjects.push_back(markerPanel->GetOwner());

    for (size_t index = 0; index < lines.size(); ++index)
    {
        auto go = std::make_unique<diji::GameObject>();
        sf::Text& lineText = go->AddComponent<diji::TextComp>(lines[index], MARKER_FONT, sf::Color::White, true)->GetText();
        lineText.setCharacterSize(characterSize);
        go->AddComponent<diji::Render>();

        const float lineSpacing = lineText.getFont().getLineSpacing(characterSize);
        const float lineOffset = (static_cast<float>(index) - static_cast<float>(lines.size() - 1) * 0.5f) * lineSpacing;

        diji::GameObject* marker = diji::SceneManager::GetInstance().SpawnGameObject("X_MarkerText", std::move(go), sf::Vector2f{ center.x, center.y + lineOffset });
        marker->SetRenderLayer(gameData.GetEditorData().markerRenderLayer);
        m_MarkerObjects.push_back(marker);
        markerPanel->AddTarget(marker);
    }
}

void superMarioBros::Selector::SpawnMazeLoopMarkers(const MazeLoopInfo& mazeLoopInfo, const int zoneNumber)
{
    const GameData& gameData = GameData::GetInstance();
    const EditorData& editorData = gameData.GetEditorData();
    const diji::GameObject* markerTemplate = m_MazeLoopMarkerTemplateUPtr.get();

    for (const auto& [column, firstRow, lastRow] : mazeLoopInfo.path)
    {
        for (int row = firstRow; row <= lastRow; ++row)
            SpawnMarker(sf::Vector2i{ column, row }, MAZE_LOOP_PATH_FRAME, markerTemplate);
    }

    for (int row = 0; row < gameData.GetWorldData().maxLevelHeight; ++row)
    {
        SpawnMarker(sf::Vector2i{ mazeLoopInfo.repeatColumn, row }, MAZE_LOOP_REPEAT_FRAME, markerTemplate);
        SpawnMarker(sf::Vector2i{ mazeLoopInfo.triggerColumn, row }, MAZE_LOOP_SEAM_FRAME, markerTemplate);
    }

    SpawnMarkerText(sf::Vector2i{ mazeLoopInfo.repeatColumn, editorData.repeatZoneLabelRow }, std::vformat(editorData.repeatZoneFromText, std::make_format_args(zoneNumber)));
    SpawnMarkerText(sf::Vector2i{ mazeLoopInfo.triggerColumn, editorData.repeatZoneLabelRow }, std::vformat(editorData.repeatZoneToText, std::make_format_args(zoneNumber)));

    if (mazeLoopInfo.path.empty())
        return;

    const sf::Vector2i pathLabelCell{ mazeLoopInfo.path.front().column, mazeLoopInfo.path.front().firstRow - editorData.repeatZoneTextRowsAbove };
    SpawnMarkerText(pathLabelCell, std::vformat(editorData.repeatZonePathText, std::make_format_args(zoneNumber)));
}

void superMarioBros::Selector::BuildAllPlatforms()
{
    for (int row = 0; row < GameData::GetInstance().GetWorldData().maxLevelHeight; ++row)
    {
        for (const sf::Vector2i& run : FindPlatformRunsInRow(row))
            BuildPlatformRun(row, run.x, run.y);
    }

    LinkBalanceLifts();
}

void superMarioBros::Selector::RebuildPlatformRow(const int row)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();

    const std::vector<PlatformRun> oldRuns = m_PlatformRunsMap[row];
    for (const PlatformRun& oldRun : oldRuns)
        oldRun.object->Destroy();
    m_PlatformRunsMap.erase(row);

    const std::vector<sf::Vector2i> newRuns = FindPlatformRunsInRow(row);
    std::vector<PlatformInfo> newPlatforms;
    for (const sf::Vector2i& run : newRuns)
    {
        for (const PlatformRun& oldRun : oldRuns)
        {
            const bool isOverlapping = oldRun.col < run.x + run.y && run.x < oldRun.col + oldRun.width;
            if (isOverlapping == false)
                continue;

            const PlatformInfo* oldInfo = levelEditorManager.FindPlatformInfo(sf::Vector2i{ oldRun.col, row });
            if (oldInfo == nullptr)
                continue;

            newPlatforms.push_back(PlatformInfo{ .cell = sf::Vector2i{ run.x, row }, .direction = oldInfo->direction, .range = oldInfo->range });
            break;
        }
    }

    levelEditorManager.ReplaceRowPlatforms(row, newPlatforms);

    for (const sf::Vector2i& run : newRuns)
        BuildPlatformRun(row, run.x, run.y);

    LinkBalanceLifts();
}

void superMarioBros::Selector::BuildPlatformRun(const int row, const int col, const int width)
{
    const PlatformInfo* platformInfo = LevelEditorManager::GetInstance().FindPlatformInfo(sf::Vector2i{ col, row });
    const TileId tileId = LevelEditorManager::GetInstance().GetLevelInfoAtPos(col, row);
    const diji::GameObject* platform = GameManager::GetInstance().PlaceNewPlatform(col, row, width, platformInfo, tileId);
    m_PlatformRunsMap[row].push_back(PlatformRun{ .col = col, .width = width, .object = platform });
}

void superMarioBros::Selector::LinkBalanceLifts() const
{
    for (const BalanceLiftInfo& balanceLift : LevelEditorManager::GetInstance().GetCurrentMapInfo().balanceLifts)
    {
        const PlatformRun* leftRun = FindPlatformRunAt(balanceLift.left.y, balanceLift.left.x);
        const PlatformRun* rightRun = FindPlatformRunAt(balanceLift.right.y, balanceLift.right.x);
        if (leftRun == nullptr || rightRun == nullptr)
            continue;

        BalanceLift* leftLift = leftRun->object->GetComponent<BalanceLift>();
        BalanceLift* rightLift = rightRun->object->GetComponent<BalanceLift>();
        if (leftLift == nullptr || rightLift == nullptr)
            continue;

        leftLift->LinkPartner(rightLift);
    }
}

std::vector<sf::Vector2i> superMarioBros::Selector::FindPlatformRunsInRow(const int row) const
{
    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const int cols = static_cast<int>(levelEditorManager.GetLevelInfo().size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;

    std::vector<sf::Vector2i> runs;
    int col = 0;
    while (col < cols)
    {
        const TileId tileId = levelEditorManager.GetLevelInfoAtPos(col, row);
        if (IsPlatformTile(tileId) == false)
        {
            ++col;
            continue;
        }

        const int startCol = col;
        const bool hasFixedWidth = GameData::GetInstance().GetTileInfo(tileId).platformWidth > 0.0f;
        ++col;
        while (hasFixedWidth == false && col < cols && levelEditorManager.GetLevelInfoAtPos(col, row) == tileId)
            ++col;

        runs.emplace_back(startCol, col - startCol);
    }

    return runs;
}

bool superMarioBros::Selector::IsPlatformTile(const TileId tileId)
{
    return GameData::GetInstance().GetTileInfo(tileId).builder == TileBuilder::Platform;
}

const superMarioBros::Selector::PlatformRun* superMarioBros::Selector::FindPlatformRunAt(const int row, const int col) const
{
    const auto it = m_PlatformRunsMap.find(row);
    if (it == m_PlatformRunsMap.end())
        return nullptr;

    const auto runIt = std::ranges::find_if(it->second, [col](const PlatformRun& run)
    {
        return col >= run.col && col < run.col + run.width;
    });

    return runIt != it->second.end() ? &*runIt : nullptr;
}

void superMarioBros::Selector::BeginPlatformEdit(const int row, const int col)
{
    const PlatformRun* run = FindPlatformRunAt(row, col);
    if (run == nullptr)
        return;

    const sf::Vector2i cell{ run->col, row };
    const PlatformInfo* platformInfo = LevelEditorManager::GetInstance().FindPlatformInfo(cell);
    m_EditingPlatform = platformInfo != nullptr ? *platformInfo : PlatformInfo{ .cell = cell, .direction = diji::Directions::None, .range = 0 };
    RefreshMarkers();
}

void superMarioBros::Selector::MoveEditingPlatform(const sf::Vector2f& direction)
{
    if (m_EditingPlatform.has_value() == false)
        return;

    const diji::Directions pressedDirection = diji::Helpers::VectorToDirection(direction);
    PlatformInfo editedPlatform = m_EditingPlatform.value();

    if (editedPlatform.direction == diji::Directions::None)
    {  // NOLINT(bugprone-branch-clone)
        editedPlatform.direction = pressedDirection;
        editedPlatform.range = 0;
    }
    else if (pressedDirection == editedPlatform.direction)
    {
        ++editedPlatform.range;
    }
    else if (pressedDirection == diji::Helpers::GetOppositeDirection(editedPlatform.direction))
    {
        if (editedPlatform.range > 0)
            --editedPlatform.range;
        else
            editedPlatform.direction = diji::Directions::None;
    }
    else
    {
        editedPlatform.direction = pressedDirection;
        editedPlatform.range = 0;
    }

    if (IsPlatformEndInsideLevel(editedPlatform) == false)
    {
        ShowRefusal("The platform would move outside the level");
        return;
    }

    m_EditingPlatform = editedPlatform;
    RefreshMarkers();
}

void superMarioBros::Selector::ConfirmPlatformEdit()
{
    if (m_EditingPlatform.has_value() == false)
        return;

    const PlatformInfo editedPlatform = m_EditingPlatform.value();
    m_EditingPlatform.reset();
    LevelEditorManager::GetInstance().SetPlatformInfo(editedPlatform);
}

void superMarioBros::Selector::CancelPlatformEdit()
{
    m_EditingPlatform.reset();
    RefreshMarkers();
}

void superMarioBros::Selector::MoveEditedLevelObject(const sf::Vector2f& direction)
{
    if (IsDrawingMazeLoopPath())
        MoveMazeLoopPath(direction);
    else if (IsEditingPlatform())
        MoveEditingPlatform(direction);
    else if (IsEditingFireBar())
        MoveEditingFireBar(direction);
}

void superMarioBros::Selector::ConfirmLevelObjectEdit()
{
    if (IsDrawingMazeLoopPath())
    {
        ConfirmMazeLoopPath();
        return;
    }

    if (IsEditingPlatform())
    {
        ConfirmPlatformEdit();
        return;
    }

    m_EditingFireBar.reset();
    m_FireBarBeforeEdit.reset();
}

void superMarioBros::Selector::CancelLevelObjectEdit()
{
    if (IsDrawingMazeLoopPath())
    {
        CancelMazeLoopPath();
        return;
    }

    if (IsEditingPlatform())
    {
        CancelPlatformEdit();
        return;
    }

    if (IsEditingFireBar() == false || m_FireBarBeforeEdit.has_value() == false)
        return;

    const FireBarInfo fireBarBeforeEdit = m_FireBarBeforeEdit.value();
    m_EditingFireBar.reset();
    m_FireBarBeforeEdit.reset();
    ApplyFireBarInfo(fireBarBeforeEdit);
}

void superMarioBros::Selector::BeginFireBarEdit(const GridPos& gridPos)
{
    const sf::Vector2i cell{ gridPos.col, gridPos.row };
    const FireBarInfo* fireBarInfo = LevelEditorManager::GetInstance().FindFireBarInfo(cell);
    m_FireBarBeforeEdit = fireBarInfo != nullptr ? *fireBarInfo : FireBarInfo{ .cell = cell };
    m_EditingFireBar = m_FireBarBeforeEdit;
}

void superMarioBros::Selector::MoveEditingFireBar(const sf::Vector2f& direction)
{
    if (m_EditingFireBar.has_value() == false)
        return;

    FireBarInfo editedFireBar = m_EditingFireBar.value();

    if (direction.x != 0.0f)
    {
        const int currentSpin = editedFireBar.isClockwise ? (editedFireBar.isFast ? 3 : 2) : (editedFireBar.isFast ? 0 : 1);
        const int newSpin = std::clamp(currentSpin + (direction.x > 0.0f ? 1 : -1), 0, 3);
        editedFireBar.isClockwise = newSpin >= 2;
        editedFireBar.isFast = newSpin == 0 || newSpin == 3;
    }

    if (direction.y < 0.0f)
        editedFireBar.isLong = true;
    else if (direction.y > 0.0f)
        editedFireBar.isLong = false;

    if (editedFireBar == m_EditingFireBar.value())
        return;

    m_EditingFireBar = editedFireBar;
    ApplyFireBarInfo(editedFireBar);
}

void superMarioBros::Selector::ApplyFireBarInfo(const FireBarInfo& fireBarInfo)
{
    LevelEditorManager::GetInstance().SetFireBarInfo(fireBarInfo);

    RespawnFireBar(GridPos{ .row = fireBarInfo.cell.y, .col = fireBarInfo.cell.x });
}

void superMarioBros::Selector::PlaceFireBarAt(const TileId fireBarTool, const GridPos& gridPos)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (fireBarTool == tileIds::FIRE_BAR_BLOCK_TOOL && levelEditorManager.GetLevelInfoAtPos(gridPos.col, gridPos.row) != tileIds::USED_BLOCK)
    {
        TryDeletePlacedItem(gridPos);
        CreateItemAtGridPos(tileIds::USED_BLOCK, gridPos);
    }

    const sf::Vector2i cell{ gridPos.col, gridPos.row };
    if (levelEditorManager.FindFireBarInfo(cell) == nullptr)
        levelEditorManager.SetFireBarInfo(FireBarInfo{ .cell = cell });

    RespawnFireBar(gridPos);
}

void superMarioBros::Selector::ToggleHardEnemy(const GridPos& gridPos)
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (IsEnemyTile(levelEditorManager.GetLevelInfoAtPos(gridPos.col, gridPos.row)) == false)
    {
        ShowRefusal("The hard mark only goes on an enemy");
        return;
    }

    const sf::Vector2i cell{ gridPos.col, gridPos.row };
    levelEditorManager.SetHardEnemy(cell, levelEditorManager.IsHardEnemy(cell) == false);
}

bool superMarioBros::Selector::IsEnemyTile(const TileId tileId)
{
    const TileInfo* tile = GameData::GetInstance().FindTileInfo(tileId);
    return tile != nullptr && tile->paletteSheet == PaletteSheet::Enemies && tile->builder != TileBuilder::EditorTool;
}

void superMarioBros::Selector::RespawnFireBar(const GridPos& gridPos)
{
    if (const auto it = m_PlacedFireBarsMap.find(gridPos); it != m_PlacedFireBarsMap.end())
    {
        it->second->Destroy();
        m_PlacedFireBarsMap.erase(it);
    }

    const FireBarInfo* fireBarInfo = LevelEditorManager::GetInstance().FindFireBarInfo(sf::Vector2i{ gridPos.col, gridPos.row });
    if (fireBarInfo != nullptr)
        m_PlacedFireBarsMap[gridPos] = GameManager::GetInstance().PlaceFireBar(*fireBarInfo);
}

void superMarioBros::Selector::RemoveFireBarAt(const GridPos& gridPos)
{
    LevelEditorManager::GetInstance().RemoveFireBarInfo(sf::Vector2i{ gridPos.col, gridPos.row });
    RespawnFireBar(gridPos);
}

bool superMarioBros::Selector::IsPlatformEndInsideLevel(const PlatformInfo& platformInfo) const
{
    const PlatformRun* run = FindPlatformRunAt(platformInfo.cell.y, platformInfo.cell.x);
    if (run == nullptr)
        return false;

    const sf::Vector2i endCell = platformInfo.cell + diji::Helpers::DirectionToVector<int>(platformInfo.direction) * platformInfo.range;
    const int rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    const int cols = static_cast<int>(LevelEditorManager::GetInstance().GetLevelInfo().size()) / rows;

    return endCell.y >= 0 && endCell.y < rows && endCell.x >= 0 && endCell.x + run->width <= cols;
}
