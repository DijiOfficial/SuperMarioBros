#include "BackgroundHandler.h"

#include "Engine/Components/Render.h"
#include "Engine/Components/Sprite.h"
#include "Engine/Core/GameObject.h"
#include "../../Singletons/GameData.h"
#include "../../Singletons/GameManager.h"

void superMarioBros::BackgroundHandler::Init()
{
    m_BackgroundSprite = GetOwner()->GetComponent<diji::Sprite>();

    if (m_IsBonusAreaBackground == false)
        GameManager::GetInstance().OnNewLevelLoadedEvent.AddListener(this, &BackgroundHandler::OnNewLevelLoaded);

    if (m_IsBonusAreaBackground)
        return;

    // todo: tbh this shouldn't call load level in the first place
    if (m_ShouldLoadFirstLevel)
        GameManager::GetInstance().LoadLevel();
}

void superMarioBros::BackgroundHandler::Start()
{
    if (m_IsBonusAreaBackground == false)
        return;

    LoadBonusAreaTiles();
    GetOwner()->GetComponent<diji::Render>()->DisableRender();
}

void superMarioBros::BackgroundHandler::LoadBonusAreaTiles() const
{
    const auto& gameManager = GameManager::GetInstance();
    FillVertexArray(gameManager.GetBonusAreaInfo(), gameManager.GetBonusAreaRows(), gameManager.GetBonusAreaCols(), gameManager.GetBonusAreaColumnOffset(), gameManager.GetBonusAreaCastleWallColumns());
}

void superMarioBros::BackgroundHandler::OnNewLevelLoaded() const
{
    ReloadLevelTiles();
}

void superMarioBros::BackgroundHandler::ReloadLevelTiles() const
{
    const auto& gameManager = GameManager::GetInstance();

    FillVertexArray(gameManager.GetLevelInfo(), gameManager.GetRows(), gameManager.GetCols(), 0, gameManager.GetCastleWallColumns());
}

void superMarioBros::BackgroundHandler::FillVertexArray(const std::vector<TileId>& levelData, const int rows, const int cols, const int colOffset, const std::vector<bool>& castleWallColumns) const
{
    const int tileSize = static_cast<int>(GameData::GetInstance().GetWorldData().tileSize);

    m_BackgroundSprite->SetTileSize(tileSize);
    m_BackgroundSprite->SetTileCount(rows, cols);
    m_BackgroundSprite->ResizeVertexArray();

    auto& tempVertexArray = m_BackgroundSprite->GetVertexArray();

    for (int y = 0; y < rows; ++y)
    {
        for (int x = 0; x < cols; ++x)
        {
            const int vertexIndex = (y * cols + x) * 6;
            sf::Vertex* quad = &tempVertexArray[vertexIndex];

            const float left   = static_cast<float>((x + colOffset) * tileSize);
            const float top    = static_cast<float>(y * tileSize);
            const float right  = left + tileSize;
            const float bottom = top + tileSize;

            // Triangle A
            quad[0].position = { left,  top };
            quad[1].position = { right, bottom };
            quad[2].position = { left,  bottom };

            // Triangle B
            quad[3].position = { left,  top };
            quad[4].position = { right, top };
            quad[5].position = { right, bottom };

            // Lookup tile position in texture atlas
            const sf::Vector2i atlasPos = GetDrawnAtlasCell(levelData, cols, x, y, castleWallColumns);

            const float texLeft   = static_cast<float>(atlasPos.x * tileSize);
            const float texTop    = static_cast<float>(atlasPos.y * tileSize);
            const float texRight  = texLeft + tileSize;
            const float texBottom = texTop + tileSize;

            // Triangle A texCoords
            quad[0].texCoords = { texLeft, texTop };
            quad[1].texCoords = { texRight, texBottom };
            quad[2].texCoords = { texLeft, texBottom };

            // Triangle B texCoords
            quad[3].texCoords = { texLeft, texTop };
            quad[4].texCoords = { texRight, texTop };
            quad[5].texCoords = { texRight, texBottom };
        }
    }
}

sf::Vector2i superMarioBros::BackgroundHandler::GetDrawnAtlasCell(const std::vector<TileId>& levelData, const int cols, const int x, const int y, const std::vector<bool>& castleWallColumns)
{
    const sf::Vector2i atlasCell = GetAtlasCell(levelData, cols, x, y);
    if (x >= static_cast<int>(castleWallColumns.size()) || castleWallColumns[static_cast<size_t>(x)] == false)
        return atlasCell;

    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    if (y < worldData.castleWallTopRow || y > worldData.castleWallBottomRow)
        return atlasCell;

    if (atlasCell != GameData::GetInstance().GetTileInfo(tileIds::EMPTY).backgroundCell)
        return atlasCell;

    return y == worldData.castleWallTopRow ? worldData.castleWallTopCell : worldData.castleWallBrickCell;
}

sf::Vector2i superMarioBros::BackgroundHandler::GetAtlasCell(const std::vector<TileId>& levelData, const int cols, const int x, const int y)
{
    const TileId tileID = levelData[y * cols + x];
    const TileInfo& tile = GameData::GetInstance().GetTileInfo(tileID);
    if (tileID == tileIds::EMPTY)
    {
        int aboveY = y - 1;
        while (aboveY >= 0 && levelData[aboveY * cols + x] == tileIds::EMPTY)
            --aboveY;

        if (aboveY >= 0)
        {
            const TileInfo& aboveTile = GameData::GetInstance().GetTileInfo(levelData[aboveY * cols + x]);
            if (aboveTile.fillBelowCell.has_value())
                return aboveTile.fillBelowCell.value();
        }
    }

    if (tile.topCell.has_value())
    {
        const bool isBelowTopTile = y > 0 && levelData[(y - 1) * cols + x] == tile.topCellBelow;
        const bool isContinuingAbove = y > 1 && levelData[(y - 2) * cols + x] == tileID;
        return isBelowTopTile && isContinuingAbove == false ? tile.topCell.value() : tile.backgroundCell;
    }

    if (tile.rowEdgeCells.has_value() == false)
        return tile.backgroundCell;

    const bool hasSameLeft = x > 0 && levelData[y * cols + x - 1] == tileID;
    const bool hasSameRight = x < cols - 1 && levelData[y * cols + x + 1] == tileID;
    return PickRowEdgeCell(tile.rowEdgeCells.value(), hasSameLeft, hasSameRight);
}

sf::Vector2i superMarioBros::BackgroundHandler::PickRowEdgeCell(const RowEdgeCells& cells, const bool hasSameLeft, const bool hasSameRight)
{
    if (hasSameLeft == false)
        return cells.left;
    if (hasSameRight == false)
        return cells.right;

    return cells.middle;
}

void superMarioBros::BackgroundHandler::ApplyTile(const int x, const int y, const int cols, const TileId tileID) const
{
    const int tileSize = static_cast<int>(GameData::GetInstance().GetWorldData().tileSize);
    auto& vertices = m_BackgroundSprite->GetVertexArray();

    // safety
    if (cols == -1 || x < 0 || y < 0 || x >= cols || y >= GameData::GetInstance().GetWorldData().maxLevelHeight)
        return;

    const int vertexIndex = (y * cols + x) * 6;
    sf::Vertex* quad = &vertices[vertexIndex];

    // world position
    const float left   = static_cast<float>(x * tileSize);
    const float top    = static_cast<float>(y * tileSize);
    const float right  = left + tileSize;
    const float bottom = top + tileSize;

    // triangle A
    quad[0].position = { left,  top };
    quad[1].position = { right, bottom };
    quad[2].position = { left,  bottom };

    // triangle B
    quad[3].position = { left,  top };
    quad[4].position = { right, top };
    quad[5].position = { right, bottom };

    // atlas lookup
    const sf::Vector2i& atlasPos = GameData::GetInstance().GetTileInfo(tileID).backgroundCell;

    const float texLeft   = static_cast<float>(atlasPos.x * tileSize);
    const float texTop    = static_cast<float>(atlasPos.y * tileSize);
    const float texRight  = texLeft + tileSize;
    const float texBottom = texTop + tileSize;

    // triangle A texcoords
    quad[0].texCoords = { texLeft,  texTop };
    quad[1].texCoords = { texRight, texBottom };
    quad[2].texCoords = { texLeft,  texBottom };

    // triangle B texcoords
    quad[3].texCoords = { texLeft,  texTop };
    quad[4].texCoords = { texRight, texTop };
    quad[5].texCoords = { texRight, texBottom };
}

void superMarioBros::BackgroundHandler::TempReload(const int cols, const std::vector<TileId>& levelData) const
{
    const int tileSize = static_cast<int>(GameData::GetInstance().GetWorldData().tileSize);

    m_BackgroundSprite->SetTileSize(tileSize);
    m_BackgroundSprite->SetTileCount(cols, GameData::GetInstance().GetWorldData().maxLevelHeight);
    m_BackgroundSprite->ResizeVertexArray();

    auto& tempVertexArray = m_BackgroundSprite->GetVertexArray();
    const std::vector<bool> castleWallColumns = GameManager::GetInstance().GetEditorCastleWallColumns(cols);

    for (int y = 0; y < GameData::GetInstance().GetWorldData().maxLevelHeight; ++y)
    {
        for (int x = 0; x < cols; ++x)
        {
            const int vertexIndex = (y * cols + x) * 6;
            sf::Vertex* quad = &tempVertexArray[vertexIndex];

            const float left   = static_cast<float>(x * tileSize);
            const float top    = static_cast<float>(y * tileSize);
            const float right  = left + tileSize;
            const float bottom = top + tileSize;

            // Triangle A
            quad[0].position = { left,  top };
            quad[1].position = { right, bottom };
            quad[2].position = { left,  bottom };

            // Triangle B
            quad[3].position = { left,  top };
            quad[4].position = { right, top };
            quad[5].position = { right, bottom };

            // Lookup tile position in texture atlas
            const sf::Vector2i atlasPos = GetDrawnAtlasCell(levelData, cols, x, y, castleWallColumns);

            const float texLeft   = static_cast<float>(atlasPos.x * tileSize);
            const float texTop    = static_cast<float>(atlasPos.y * tileSize);
            const float texRight  = texLeft + tileSize;
            const float texBottom = texTop + tileSize;

            // Triangle A texCoords
            quad[0].texCoords = { texLeft, texTop };
            quad[1].texCoords = { texRight, texBottom };
            quad[2].texCoords = { texLeft, texBottom };

            // Triangle B texCoords
            quad[3].texCoords = { texLeft, texTop };
            quad[4].texCoords = { texRight, texTop };
            quad[5].texCoords = { texRight, texBottom };
        }
    }
}
