#pragma once
#include "Engine/Components/Component.h"
#include "../../Helpers/LevelData.h"

#include <SFML/Graphics/Vertex.hpp>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Sprite;
}

namespace superMarioBros
{
    struct RowEdgeCells;

    class BackgroundHandler final : public diji::Component
    {
    public:
        explicit BackgroundHandler(diji::GameObject* ownerPtr) : Component(ownerPtr) {}
        explicit BackgroundHandler(diji::GameObject* ownerPtr, const bool isBonusAreaBackground) : Component(ownerPtr), m_IsBonusAreaBackground{ isBonusAreaBackground } {}
        ~BackgroundHandler() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;
        
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void DisableLevelLoadingOnStart() { m_ShouldLoadFirstLevel = false; }
        void ApplyTile(int x, int y, int cols, TileId tileID) const;
        void ReloadLevelTiles() const;
        void TempReload(const int cols, const std::vector<TileId>& levelData) const;
        void LoadBonusAreaTiles() const;
        [[nodiscard]] static sf::Vector2i PickRowEdgeCell(const RowEdgeCells& cells, bool hasSameLeft, bool hasSameRight);

    private:
        static constexpr size_t QUAD_VERTICES = 6;
        static constexpr int LAYER_COUNT = 2;

        diji::Sprite* m_BackgroundSprite = nullptr;

        bool m_ShouldLoadFirstLevel = true;
        bool m_IsBonusAreaBackground = false;
        void OnNewLevelLoaded() const;
        void FillVertexArray(const std::vector<TileId>& levelData, int rows, int cols, int colOffset, const std::vector<bool>& castleWallColumns, const std::vector<TileId>& coverTiles) const;
        static void WriteQuad(sf::Vertex* quad, float left, float top, int tileSize, const sf::Vector2i& atlasPos);
        [[nodiscard]] static sf::Vector2i GetAtlasCell(const std::vector<TileId>& levelData, int cols, int x, int y);
        [[nodiscard]] static sf::Vector2i GetDrawnAtlasCell(const std::vector<TileId>& levelData, int cols, int x, int y, const std::vector<bool>& castleWallColumns);
    };
}
