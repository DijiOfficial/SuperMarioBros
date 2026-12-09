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
    FillVertexArray(gameManager.GetBonusAreaInfo(), gameManager.GetBonusAreaRows(), gameManager.GetBonusAreaCols(), gameManager.GetBonusAreaColumnOffset(), gameManager.GetBonusAreaCastleWallColumns(), gameManager.GetBonusAreaBackgroundCoverTiles());
}

void superMarioBros::BackgroundHandler::OnNewLevelLoaded() const
{
    ReloadLevelTiles();
}

void superMarioBros::BackgroundHandler::ReloadLevelTiles() const
{
    const auto& gameManager = GameManager::GetInstance();

    FillVertexArray(gameManager.GetLevelInfo(), gameManager.GetRows(), gameManager.GetCols(), 0, gameManager.GetCastleWallColumns(), gameManager.GetBackgroundCoverTiles());
}

void superMarioBros::BackgroundHandler::FillVertexArray(const std::vector<TileId>& levelData, const int rows, const int cols, const int colOffset, const std::vector<bool>& castleWallColumns, const std::vector<TileId>& coverTiles) const
{
    const GameData& gameData = GameData::GetInstance();
    const int tileSize = static_cast<int>(gameData.GetWorldData().tileSize);

    m_BackgroundSprite->SetTileSize(tileSize);
    m_BackgroundSprite->SetTileCount(cols, rows * LAYER_COUNT);
    m_BackgroundSprite->ResizeVertexArray();

    auto& tempVertexArray = m_BackgroundSprite->GetVertexArray();
    const size_t tileLayerStart = static_cast<size_t>(rows * cols) * QUAD_VERTICES;

    for (int y = 0; y < rows; ++y)
    {
        for (int x = 0; x < cols; ++x)
        {
            const size_t cellIndex = static_cast<size_t>(y * cols + x);
            const float left = static_cast<float>((x + colOffset) * tileSize);
            const float top = static_cast<float>(y * tileSize);

            const TileId coverTile = cellIndex < coverTiles.size() ? coverTiles[cellIndex] : tileIds::EMPTY;
            WriteQuad(&tempVertexArray[cellIndex * QUAD_VERTICES], left, top, tileSize, gameData.GetTileInfo(coverTile).backgroundCell);
            WriteQuad(&tempVertexArray[tileLayerStart + cellIndex * QUAD_VERTICES], left, top, tileSize, GetDrawnAtlasCell(levelData, cols, x, y, castleWallColumns));
        }
    }
}

void superMarioBros::BackgroundHandler::WriteQuad(sf::Vertex* quad, const float left, const float top, const int tileSize, const sf::Vector2i& atlasPos)
{
    const float size = static_cast<float>(tileSize);
    const float right = left + size;
    const float bottom = top + size;

    quad[0].position = { left,  top };
    quad[1].position = { right, bottom };
    quad[2].position = { left,  bottom };
    quad[3].position = { left,  top };
    quad[4].position = { right, top };
    quad[5].position = { right, bottom };

    const float texLeft = static_cast<float>(atlasPos.x) * size;
    const float texTop = static_cast<float>(atlasPos.y) * size;
    const float texRight = texLeft + size;
    const float texBottom = texTop + size;

    quad[0].texCoords = { texLeft, texTop };
    quad[1].texCoords = { texRight, texBottom };
    quad[2].texCoords = { texLeft, texBottom };
    quad[3].texCoords = { texLeft, texTop };
    quad[4].texCoords = { texRight, texTop };
    quad[5].texCoords = { texRight, texBottom };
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

    const size_t tileLayerStart = vertices.getVertexCount() / LAYER_COUNT;
    const size_t vertexIndex = tileLayerStart + static_cast<size_t>(y * cols + x) * QUAD_VERTICES;
    WriteQuad(&vertices[vertexIndex], static_cast<float>(x * tileSize), static_cast<float>(y * tileSize), tileSize, GameData::GetInstance().GetTileInfo(tileID).backgroundCell);
}

void superMarioBros::BackgroundHandler::TempReload(const int cols, const std::vector<TileId>& levelData) const
{
    const int rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    const GameManager& gameManager = GameManager::GetInstance();
    FillVertexArray(levelData, rows, cols, 0, gameManager.GetEditorCastleWallColumns(cols), gameManager.GetEditorBackgroundCoverTiles(rows, cols));
}
