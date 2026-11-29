#pragma once
#include "Engine/Components/Component.h"
#include "../../Helpers/Vector2iHash.h"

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
            
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void SetFramePosition(int frameX, int frameY);
        void ActivateBackgroundTexture() const;
        void DeactivateBackgroundTexture() const;

        void TryPlaceItem();
        void TryHoldPlaceItem();
        void SetBackgroundHandlerRef(BackgroundHandler* backgroundHandler) { m_BackgroundHandlerRef = backgroundHandler; }
        void UpdatePreviewItems();
        void EnablePreview() const;
        void DisablePreview() const;
        [[nodiscard]] sf::Vector2i GetGridPosFromChar(char itemChar) const;
        void SelectEnemy(const sf::Vector2i& frame);
        [[nodiscard]] bool IsEnemyCell(const sf::Vector2i& frame) const { return m_EnemyGridToCharMap.contains(frame); }
        void SelectItemFromChar(char itemChar);

    private:
        static constexpr sf::Vector2i START_TOOL_FRAME{ 2, 4 };
        static constexpr sf::Vector2i WARP_TOOL_FRAME{ 3, 4 };
        static constexpr sf::Vector2i ARRIVAL_TOOL_FRAME{ 2, 5 };
        static constexpr sf::Vector2f ENEMY_OFFSET{ 25.0f, 0.0f };
        inline static const std::string TILES_SELECTION_SHEET = "graphics/tiles_sheet_selection.png";
        inline static const std::string ENEMIES_SELECTION_SHEET = "graphics/enemies_sheet_selection.png";

        sf::Vector2i m_CurrentFramePos{ -1, -1 };
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::GameObject* m_TextureGO = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderComp = nullptr;
        diji::SpriteRenderComponent* m_TemplateSpriteRenderComp = nullptr;
        diji::SpriteRenderComponent* m_EnemyTemplateSpriteRenderComp = nullptr;
        BackgroundHandler* m_BackgroundHandlerRef = nullptr;
        SelectorControls* m_SelectorControlsRef = nullptr;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_EnemyTemplateUPtr = nullptr;
        std::vector<const diji::GameObject*> m_MarkerObjects;
        char m_SelectedEnemyChar = '\0';
        bool m_IsEnemySelected = false;
        bool m_IsHolding = false;
        int m_StartingRow = 0;
        int m_StartingCol = 0;
        sf::Vector2f m_StartingPos{ 0.0f, 0.0f };

        void CreateBackgroundTexture();
        [[nodiscard]] bool IsMarkerToolSelected() const;
        void TryPlaceMarker(const sf::Vector2i& cell) const;
        void TryPlaceWarpEntrance(const sf::Vector2i& cell, char tile) const;
        void PlaceArrival(const sf::Vector2i& cell, char tile) const;
        void RefreshMarkers();
        void SpawnMarker(const sf::Vector2i& cell, const sf::Vector2i& frame);
        void SelectArrivalTool();
        void OnPlayTestToggled(bool isPlayTesting);
        [[nodiscard]] char GetSelectedItemChar() const;
        [[nodiscard]] const diji::GameObject* GetPreviewTemplate() const;
        [[nodiscard]] sf::Vector2f GetPreviewOffset() const;
        void SetSelectedSheet(bool isEnemySheet);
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
        bool HandleSpecialItems(char item, const GridPos& gridPos);
        void CreateItemAtGridPos(char itemChar, const GridPos& gridPos);
        void CreateAllSpecialBlocks();
        void TryDeletePlacedItem(const GridPos& gridPos);
        void HandleCreatingSpecialBlocks(const char itemChar, const GridPos& gridPos);
        void TryPlaceCheckPoint(const GridPos& gridPos);
        void RemoveAllCheckPoints();
        void PlaceEnemy(char enemyChar, const GridPos& gridPos);
        void TryPlacePiranhaPlant(const GridPos& gridPos);
        [[nodiscard]] std::optional<GridPos> GetPipeTopLeft(const GridPos& gridPos) const;

        // todo: read those from a data file?
        const std::unordered_map<sf::Vector2i, char, Vector2iHash> m_EnemyGridToCharMap =
        {
            { {0, 0}, 'g' }, // Goomba
            { {1, 0}, 'h' }, // Goomba offset by 25
            { {2, 0}, 'o' }, // Koopa Troopa
            { {3, 0}, 'p' }, // Koopa Troopa offset by 25
            { {0, 1}, 's' }, // Piranha Plant
            { {2, 1}, 'L' }, // Red Koopa Troopa
            { {3, 1}, 'M' }, // Red Koopa Troopa offset by 25
        };

        std::unordered_map<sf::Vector2i, char, Vector2iHash> m_GridToCharMap =
        {
            { {0, 0}, '0' },
            { {0, 1}, '0' },
            { {0, 2}, '7' }, // Side Pipe Top Right
            { {0, 3}, 'a' }, // Side Pipe Top Left
            { {0, 4}, 'e' }, // Lucky Block Coin
            { {0, 5}, '1' }, // Floor
            { {0, 6}, '2' }, // Stair
            { {0, 7}, 'd' }, // Breakable Block
            { {0, 8}, 'q' }, // Static Coin
            { {1, 0}, '3' }, // Pipe Top Left
            { {1, 1}, '5' }, // Pipe Middle Left
            { {1, 2}, '8' }, // Side Pipe Middle Right
            { {1, 3}, 'b' }, // Side Pipe Middle Left
            { {1, 4}, 'x' }, // Lucky Block Power Up
            { {1, 5}, 'w' }, // Ground Green
            { {1, 6}, 'G' }, // Stair Green
            { {1, 7}, 'H' }, // Breakable Block Green
            { {1, 8}, '!' }, // Mushroom / Power Up
            { {2, 0}, '4' }, // Pipe Top Right
            { {2, 1}, '6' }, // Pipe Middle Right
            { {2, 2}, '9' }, // Side Pipe Bottom Right
            { {2, 3}, 'c' }, // Side Pipe Bottom Left
            { {2, 6}, '0' },
            { {2, 7}, '0' },
            { {2, 8}, '"' }, // 1up Mushroom
            { {3, 0}, 'k' }, // Flag
            { {3, 1}, 'j' }, // Pole
            { {3, 2}, '0' },
            { {3, 3}, '0' },
            { {3, 5}, 'r' }, // CheckPoint
            { {3, 6}, '0' },
            { {3, 7}, '0' },
            { {3, 8}, '$' }, // Star
        };

        std::unordered_map<char, sf::Vector2i> m_CharToGridMap =
        {
            { 'x', {1, 4} }, // Lucky Block Power Up
            { 'f', {0, 8} }, // Static Coin
            { 'z', {0, 8} }, // Static Coin
            { 'i', {3, 8} }, // Star
            { 'u', {3, 8} }, // Star
            { 'v', {1, 8} }, // Mushroom
            { 'I', {1, 8} }, // Mushroom
            { 'J', {2, 8} }, // 1up Mushroom
            { 'K', {2, 8} }, // 1up Mushroom
            { 'r', {3, 5} }, // CheckPoint
        };

        std::unordered_map<char, std::pair<char, char>> m_ReplacementsMap =
        {
            {'!', {'v', 'I'}},
            {'q', {'f', 'z'}},
            {'$', {'i', 'u'}},
            {'"', {'J', 'K'}}
        };
    };
}
