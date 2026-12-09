#pragma once
#include "Engine/Components/Component.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/TimerManager.h"
#include "../../Helpers/LevelData.h"
#include "../../Helpers/Vector2iHash.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace diji
{
    class Transform;
    class SpriteRenderComponent;
}

namespace superMarioBros
{
    class BackgroundHandler;
    class SelectorControls;

    class Selector final : public diji::Component
    {
    public:
        explicit Selector(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~Selector() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;
            
        void Update() override;
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void SetFramePosition(int frameX, int frameY);
        void ActivateBackgroundTexture() const;
        void DeactivateBackgroundTexture() const;

        void TryPlaceItem();
        void DeleteHoveredItem();
        void TryHoldPlaceItem();
        void SetBackgroundHandlerRef(BackgroundHandler* backgroundHandler) { m_BackgroundHandlerRef = backgroundHandler; }
        void UpdatePreviewItems();
        void EnablePreview() const;
        void DisablePreview() const;
        [[nodiscard]] sf::Vector2i GetGridPosFromTileId(TileId itemTileId) const;
        void SelectEnemy(const sf::Vector2i& frame);
        [[nodiscard]] bool IsEnemyCell(const sf::Vector2i& frame) const { return m_EnemyGridToTileIdMap.contains(frame); }
        [[nodiscard]] bool IsBlockCell(const sf::Vector2i& frame) const { return m_GridToTileIdMap.contains(frame) || IsMarkerToolFrame(frame); }
        void SelectItemFromTileId(TileId itemTileId);
        [[nodiscard]] bool IsEditingPlatform() const { return m_EditingPlatform.has_value(); }
        void MoveEditingPlatform(const sf::Vector2f& direction);
        void ConfirmPlatformEdit();
        void CancelPlatformEdit();
        [[nodiscard]] bool IsEditingFireBar() const { return m_EditingFireBar.has_value(); }
        [[nodiscard]] bool IsDrawingMazeLoopPath() const;
        [[nodiscard]] bool IsEditingLevelObject() const { return IsEditingPlatform() || IsEditingFireBar() || IsDrawingMazeLoopPath(); }
        void UndoMazeLoopPathStep();
        void ResizeMazeLoopPathThickness(int delta);
        void MoveEditedLevelObject(const sf::Vector2f& direction);
        void ConfirmLevelObjectEdit();
        void CancelLevelObjectEdit();
        void ApplyTheme(AreaTheme theme);

    private:
        static constexpr sf::Vector2i START_TOOL_FRAME{ 6, 2 };
        static constexpr sf::Vector2i WARP_TOOL_FRAME{ 0, 4 };
        static constexpr sf::Vector2i ARRIVAL_TOOL_FRAME{ 1, 4 };
        static constexpr sf::Vector2i DROP_ZONE_TOOL_FRAME{ 2, 4 };
        static constexpr sf::Vector2i MAZE_LOOP_TOOL_FRAME{ 3, 4 };
        static constexpr sf::Vector2i CASTLE_WALL_TOOL_FRAME{ 4, 4 };
        static constexpr sf::Vector2f ENEMY_OFFSET{ 25.0f, 0.0f };
        static constexpr sf::Vector2i PLATFORM_END_MARKER_FRAME{ 4, 0 };
        static constexpr sf::Vector2i MAZE_LOOP_PATH_FRAME{ 2, 0 };
        static constexpr sf::Vector2i MAZE_LOOP_SEAM_FRAME{ 3, 0 };
        static constexpr sf::Vector2i MAZE_LOOP_REPEAT_FRAME{ 4, 0 };
        static constexpr sf::Vector2i MAZE_LOOP_PATH_START_FRAME{ 4, 1 };
        static constexpr sf::Vector2i NO_COVER_BADGE_FRAME{ 0, 0 };
        static constexpr sf::Vector2i COVER_EVERYTHING_BADGE_FRAME{ 1, 0 };
        static constexpr sf::Vector2i COVER_BACKGROUND_BADGE_FRAME{ 2, 0 };
        inline static const std::string MAZE_LOOP_PATH_HINT = "Draw Mario's path with the arrows\nShift+Up/Down or LB/RB: path thickness\nBackspace or X: undo\nEnter or A: place the end   Escape or B: cancel";
        inline static const std::string TILES_SELECTION_SHEET = "graphics/tiles_sheet_selection.png";
        inline static const std::string ENEMIES_SELECTION_SHEET = "graphics/enemies_sheet_selection.png";
        inline static const std::string TILES_SHEET = "graphics/tiles_sheet.png";
        inline static const std::string PLATFORM_ARROWS_SHEET = "graphics/editor_platform_arrows.png";
        inline static const std::string MAZE_LOOP_MARKERS_SHEET = "graphics/editor_maze_loop_markers.png";
        inline static const std::string HARD_ENEMY_BADGE = "graphics/editor_hard_badge.png";
        inline static const std::string MARKER_FONT = "fonts/PressStart2P-vaV7.ttf";

        std::string m_TilesSelectionSheet = TILES_SELECTION_SHEET;
        std::string m_TilesSheet = TILES_SHEET;
        std::optional<sf::Vector2i> m_EdgePreviewCell;
        std::string m_EnemiesSelectionSheet = ENEMIES_SELECTION_SHEET;
        sf::Vector2i m_CurrentFramePos{ -1, -1 };
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::GameObject* m_TextureGO = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderComp = nullptr;
        diji::SpriteRenderComponent* m_TemplateSpriteRenderComp = nullptr;
        diji::SpriteRenderComponent* m_EnemyTemplateSpriteRenderComp = nullptr;
        diji::SpriteRenderComponent* m_CoverModeBadgeSpriteComp = nullptr;
        BackgroundHandler* m_BackgroundHandlerRef = nullptr;
        SelectorControls* m_SelectorControlsRef = nullptr;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_EnemyTemplateUPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_PlatformArrowTemplateUPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_MazeLoopMarkerTemplateUPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_HardEnemyBadgeTemplateUPtr = nullptr;
        std::optional<PlatformInfo> m_EditingPlatform;
        std::optional<FireBarInfo> m_EditingFireBar;
        std::optional<FireBarInfo> m_FireBarBeforeEdit;
        std::vector<const diji::GameObject*> m_MarkerObjects;

        struct MazeLoopPathStep
        {
            sf::Vector2i cell;
            int thickness{};
            diji::Directions direction = diji::Directions::None;
        };
        std::vector<MazeLoopPathStep> m_MazeLoopPathSteps;
        diji::GameObject* m_RefusalText = nullptr;
        diji::TimerManager::TimerHandle m_RefusalTimerHandle = 0;
        TileId m_SelectedEnemyTileId = tileIds::NONE;
        bool m_IsEnemySelected = false;
        bool m_IsHolding = false;
        int m_StartingRow = 0;
        int m_StartingCol = 0;
        sf::Vector2f m_StartingPos{ 0.0f, 0.0f };

        void CreateBackgroundTexture();
        void CreateCoverModeBadge();
        void RefreshCoverModeBadge() const;
        [[nodiscard]] bool IsBackgroundCoverSelected() const;
        [[nodiscard]] bool IsMarkerToolSelected() const;
        [[nodiscard]] static bool IsMarkerToolFrame(const sf::Vector2i& frame);
        void CreateRefusalText();
        void ShowRefusal(const std::string& message);
        void ShowMessage(const std::string& message, float duration);
        void TryPlaceMarker(const sf::Vector2i& cell);
        void TryPlaceWarpEntrance(const sf::Vector2i& cell, TileId tile);
        void PlaceArrival(const sf::Vector2i& cell, TileId tile);
        void TryPlaceMazeLoopMarker(const sf::Vector2i& cell);
        void TryPlaceCastleWall(int column);
        void ReloadBackground() const;
        void MoveMazeLoopPath(const sf::Vector2f& direction);
        void AddMazeLoopPathStep(const MazeLoopPathStep& step);
        void ApplyMazeLoopPathSteps() const;
        void ConfirmMazeLoopPath();
        void CancelMazeLoopPath();
        void EndMazeLoopPath();
        [[nodiscard]] std::vector<MazeLoopPathColumn> BuildMazeLoopPath() const;
        [[nodiscard]] static int GetEditorLevelWidth();
        [[nodiscard]] static std::string GetMazeLoopPathStepRefusal(int column);
        [[nodiscard]] static std::string GetMazeLoopCompleteRefusal(const MazeLoopInfo& mazeLoopInfo);
        void RefreshMarkers();
        void SpawnMarker(const sf::Vector2i& cell, const sf::Vector2i& frame);
        void SpawnMarker(const sf::Vector2i& cell, const sf::Vector2i& frame, const diji::GameObject* markerTemplate);
        void SpawnPlatformMarkers(const PlatformInfo& platformInfo);
        void SpawnMarkerText(const sf::Vector2i& cell, const std::string& text);
        void SpawnMazeLoopMarkers(const MazeLoopInfo& mazeLoopInfo, int zoneNumber);
        void SelectArrivalTool();
        void OnPlayTestToggled(bool isPlayTesting);
        [[nodiscard]] TileId GetSelectedTileId() const;
        [[nodiscard]] const diji::GameObject* GetPreviewTemplate() const;
        [[nodiscard]] sf::Vector2f GetPreviewOffset() const;
        void SetSelectedSheet(bool isEnemySheet);
        void UpdateEdgePiecePreview();
        static void PrepareEnemyForEditing(const diji::GameObject* enemy);

        struct GridPos
        {
            int row;
            int col;

            bool operator==(const GridPos&) const = default;
        };
        struct GridPosHasher
        {
            size_t operator()(const GridPos& pos) const noexcept
            {
                const size_t h1 = std::hash<int>{}(pos.row);
                const size_t h2 = std::hash<int>{}(pos.col);
                return h1 ^ (h2 << 1);
            }
        };
        std::unordered_map<GridPos, diji::GameObject*, GridPosHasher> m_PreviewItemsMap;
        std::unordered_map<GridPos, std::unordered_set<const diji::GameObject*>, GridPosHasher> m_PlacedItemsMap;
        std::unordered_map<GridPos, const diji::GameObject*, GridPosHasher> m_PlacedFireBarsMap;
        bool HandleSpecialItems(TileId item, const GridPos& gridPos, bool isSinglePlacement = true);
        void CreateItemAtGridPos(TileId itemTileId, const GridPos& gridPos);
        void CreateAllSpecialBlocks();
        void TryDeletePlacedItem(const GridPos& gridPos);
        void DeleteItemAt(const GridPos& gridPos);
        void ClearPlatformRunTiles(int row, int col) const;
        void HandleCreatingSpecialBlocks(const TileId itemTileId, const GridPos& gridPos);
        void TryPlaceCheckPoint(const GridPos& gridPos);
        void RemoveAllCheckPoints();
        void PlaceEnemy(TileId enemyTileId, const GridPos& gridPos);
        void TryPlacePiranhaPlant(const GridPos& gridPos);
        [[nodiscard]] std::optional<GridPos> GetPipeTopLeft(const GridPos& gridPos) const;
        void BeginFireBarEdit(const GridPos& gridPos);
        void MoveEditingFireBar(const sf::Vector2f& direction);
        void ApplyFireBarInfo(const FireBarInfo& fireBarInfo);
        void PlaceFireBarAt(TileId fireBarTool, const GridPos& gridPos);
        void ToggleHardEnemy(const GridPos& gridPos);
        [[nodiscard]] static bool IsEnemyTile(TileId tileId);
        void RespawnFireBar(const GridPos& gridPos);
        void RemoveFireBarAt(const GridPos& gridPos);

        std::unordered_map<sf::Vector2i, TileId, Vector2iHash> m_EnemyGridToTileIdMap;
        std::unordered_map<sf::Vector2i, TileId, Vector2iHash> m_GridToTileIdMap;
        void BuildPaletteMaps();

        struct PlatformRun
        {
            int col{};
            int width{};
            const diji::GameObject* object{};
        };
        std::unordered_map<int, std::vector<PlatformRun>> m_PlatformRunsMap;
        void BuildAllPlatforms();
        void RebuildPlatformRow(int row);
        void BuildPlatformRun(int row, int col, int width);
        void LinkBalanceLifts() const;
        [[nodiscard]] std::vector<sf::Vector2i> FindPlatformRunsInRow(int row) const;
        [[nodiscard]] const PlatformRun* FindPlatformRunAt(int row, int col) const;
        [[nodiscard]] static bool IsPlatformTile(TileId tileId);
        void BeginPlatformEdit(int row, int col);
        [[nodiscard]] bool IsPlatformEndInsideLevel(const PlatformInfo& platformInfo) const;

        sf::Vector2i GetPlatformArrowFrame(const diji::Directions direction) const
        {
            switch (direction)
            {
            case diji::Directions::Up:
                return sf::Vector2i{ 0, 0 };
            case diji::Directions::Right:
                return sf::Vector2i{ 1, 0 };
            case diji::Directions::Down:
                return sf::Vector2i{ 2, 0 };
            case diji::Directions::Left:
                return sf::Vector2i{ 3, 0 };
            case diji::Directions::None:
                break;
            }

            throw std::runtime_error("A platform without a direction has no arrow.");
        }
    };
}
