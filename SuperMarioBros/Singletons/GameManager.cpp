#include "GameManager.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/Sprite.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Core/Renderer.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/PauseSingleton.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimerManager.h"
#include "GameData.h"
#include "LevelEditorManager.h"
#include "../Components/Backgrounds/BackgroundHandler.h"
#include "../Components/Backgrounds/CustomBackgroundRenderer.h"
#include "../Components/Blocks/SharedBehaviour/VineBlock.h"
#include "../Components/Enemies/BaseEnemy.h"
#include "../Components/Enemies/BulletBill.h"
#include "../Components/Other/HUD/PointsBehaviour.h"
#include "../Components/Other/LevelObjects/MazeLoop.h"
#include "../Components/Player/BroadcastPlayerPosition.h"
#include "../Components/Player/CameraClamping.h"
#include "../Components/Player/PlayerCharacter.h"
#include "../Core/GameState.h"
#include "../Helpers/WorldBuilder.h"

#include <algorithm>
#include <cmath>
#include <format>
#include <utility>
#include <fstream>
#include <sstream>

void superMarioBros::GameManager::LoadLevel()
{
    m_IsLevelAlreadyCleared = false;
    BulletBill::ResetCannonBulletCount();
    m_CurrentPlayerState = m_LastPlayerState == PlayerHealthState::Small ? PlayerHealthState::Small : PlayerHealthState::Big;

    LoadLevelData();

    const bool isTransitionLevel = m_ShouldPlayTransition;
    m_ShouldPlayTransition = false;

    const MapInfo& mapInfo = GetMapInfo(isTransitionLevel ? m_TransitionMapName : GetCurrentLevelEntry().map);
    m_LevelMusic = GetAreaMusic(mapInfo);
    if (mapInfo.start.has_value() == false)
        throw std::runtime_error(std::format("Level {} does not have a start position defined.", mapInfo.file));
    
    m_StartPosition = static_cast<sf::Vector2u>(static_cast<sf::Vector2f>(mapInfo.start.value()) * GameData::GetInstance().GetWorldData().tileSize);
    m_LevelBackground = mapInfo.background;
    m_CastleWalls = mapInfo.castleWalls;
    m_BackgroundCovers = mapInfo.backgroundCovers;
    m_LevelTheme = mapInfo.theme;
    diji::TimerManager::GetInstance().DelayUntilNextTick([background = m_LevelBackground]
    {
        ApplyBackground(background);
    });

    ReadLevelInfo(MAPS_PATH + mapInfo.file);
    RemoveHardEnemies(m_LevelInfo, m_Cols, mapInfo);
    ApplyLevelCameraBounds(GetCameraLockColumns(m_LevelInfo, m_Cols));
    if (mapInfo.mazeLoops.empty())
        m_WorldGameObject = WorldBuilder::CreateWorld(m_LevelInfo, m_Rows, m_Cols, 0, mapInfo.platforms, mapInfo.balanceLifts, mapInfo.fireBars, mapInfo.theme, mapInfo.bowserDisguise, mapInfo.hardMode, mapInfo.bowserAttack);
    else
        BuildLevelSegments(m_LevelInfo, mapInfo);
    ApplyTileTheme("B_Background", mapInfo.theme);

    OnNewLevelLoadedEvent.Broadcast();

    ResetBonusArea();
    if (isTransitionLevel)
        return;

    LoadWarps(m_WorldGameObject, mapInfo);
    PlayAreaMusic();
}

void superMarioBros::GameManager::LoadPlayTestWarps(const MapInfo& mapInfo)
{
    LoadLevelData();
    m_LevelBackground = mapInfo.background;
    m_LevelTheme = mapInfo.theme;
    m_LevelMusic = GetAreaMusic(mapInfo);
    ResetBonusArea();
    LoadWarps(m_WorldGameObject, mapInfo);
    if (mapInfo.theme == AreaTheme::Water)
        WorldBuilder::CreateWaterCurrents(m_WorldGameObject, m_LevelInfo, m_Rows, m_Cols, 0);
    PlayAreaMusic();
}

void superMarioBros::GameManager::LoadWarps(const diji::GameObject* world, const MapInfo& mapInfo)
{
    const bool isSegmented = mapInfo.mazeLoops.empty() == false;
    for (const auto& [entrance, targetMap, targetLevel, returnPoint] : mapInfo.warps)
    {
        if (entrance.direction == diji::Directions::Up)
            LinkVineWarp(world, entrance.cell, targetMap);
        else if (isSegmented == false)
            WorldBuilder::SpawnWarpEntrance(world, entrance.cell, entrance.direction, m_LevelInfo, m_Cols, 0, targetMap, targetLevel);
        if (returnPoint.has_value())
            WorldBuilder::SpawnWarpArrival(world, returnPoint->cell, returnPoint->exitType);
    }

    m_CurrentWarps = mapInfo.warps;

    WorldBuilder::SpawnWarpZoneTexts(world, mapInfo.warps);
}

void superMarioBros::GameManager::BuildLevelSegments(const std::vector<TileId>& levelInfo, const MapInfo& mapInfo)
{
    if (LevelData::HasReturningWarp(mapInfo))
        throw std::runtime_error(std::format("Level {} combines maze loops with a warp that returns (bonus area or vine), which is not supported yet.", mapInfo.file));

    m_SourceLevelInfo = levelInfo;
    m_Rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    m_SourceCols = static_cast<int>(m_SourceLevelInfo.size()) / m_Rows;
    m_SegmentedMapInfo = mapInfo;
    m_LevelLayout = { LevelRange{ .firstColumn = 0, .endColumn = m_SourceCols } };
    m_LevelSegments.clear();

    CreateEmptyWorld();
    RebuildLevelFrom(0);
}

void superMarioBros::GameManager::RepeatMazeLoop(const int layoutColumn, const MazeLoopInfo& mazeLoopInfo)
{
    int rangeStart = 0;
    for (auto it = m_LevelLayout.begin(); it != m_LevelLayout.end(); ++it)
    {
        const int rangeColumns = it->endColumn - it->firstColumn;
        if (layoutColumn >= rangeStart + rangeColumns)
        {
            rangeStart += rangeColumns;
            continue;
        }

        const auto [firstColumn, endColumn] = *it;
        const int splitColumn = firstColumn + layoutColumn - rangeStart;
        it = m_LevelLayout.erase(it);
        it = m_LevelLayout.insert(it, LevelRange{ .firstColumn = splitColumn, .endColumn = endColumn });
        it = m_LevelLayout.insert(it, LevelRange{ .firstColumn = mazeLoopInfo.repeatColumn, .endColumn = mazeLoopInfo.triggerColumn });
        if (splitColumn > firstColumn)
            m_LevelLayout.insert(it, LevelRange{ .firstColumn = firstColumn, .endColumn = splitColumn });
        break;
    }

    RebuildLevelFrom(layoutColumn);

    const auto& sceneManager = diji::SceneManager::GetInstance();
    sceneManager.GetGameObject("B_Background")->GetComponent<BackgroundHandler>()->ReloadLevelTiles();
    ApplyLevelCameraBounds(GetCameraLockColumns(m_LevelInfo, m_Cols));

    const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar");
    if (player == nullptr)
        return;

    std::vector<diji::Collider*> rebuiltColliders;
    for (const auto& [firstColumn, objects] : m_LevelSegments)
    {
        if (firstColumn < layoutColumn)
            continue;

        for (const diji::GameObject* object : objects)
            CollectColliders(object, rebuiltColliders);
    }

    diji::Collider* playerCollider = player->GetComponent<diji::Collider>();
    for (diji::Collider* collider : rebuiltColliders)
    {
        if (m_EnemyColliders.contains(collider))
            playerCollider->OverlapCollider(collider);
    }
}

void superMarioBros::GameManager::CollectColliders(const diji::GameObject* object, std::vector<diji::Collider*>& colliders)
{
    if (diji::Collider* collider = object->GetCollider())
        colliders.push_back(collider);

    for (const diji::Transform* childTransform : object->GetRootComponent()->GetChildren())
        CollectColliders(childTransform->GetGameObject(), colliders);
}

std::vector<int> superMarioBros::GameManager::GetLayoutColumns(const int sourceColumn) const
{
    std::vector<int> layoutColumns;
    int rangeStart = 0;
    for (const auto& [firstColumn, endColumn] : m_LevelLayout)
    {
        if (sourceColumn >= firstColumn && sourceColumn < endColumn)
            layoutColumns.push_back(rangeStart + sourceColumn - firstColumn);

        rangeStart += endColumn - firstColumn;
    }

    return layoutColumns;
}

int superMarioBros::GameManager::GetSourceColumn(const int layoutColumn) const
{
    int rangeStart = 0;
    for (const auto& [firstColumn, endColumn] : m_LevelLayout)
    {
        const int rangeColumns = endColumn - firstColumn;
        if (layoutColumn < rangeStart + rangeColumns)
            return firstColumn + layoutColumn - rangeStart;

        rangeStart += rangeColumns;
    }

    throw std::runtime_error(std::format("Layout column {} is outside of the level.", layoutColumn));
}

std::vector<int> superMarioBros::GameManager::GetMazeLoopTriggerColumns(const int sourceColumn) const
{
    std::vector<int> triggerColumns = GetLayoutColumns(sourceColumn);
    std::erase_if(triggerColumns, [this, sourceColumn](const int layoutColumn)
    {
        return layoutColumn == 0 || GetSourceColumn(layoutColumn - 1) != sourceColumn - 1;
    });

    return triggerColumns;
}

void superMarioBros::GameManager::RebuildLevelFrom(const int layoutColumn)
{
    for (const auto& [firstColumn, objects] : m_LevelSegments)
    {
        if (firstColumn < layoutColumn)
            continue;

        std::vector<diji::Collider*> destroyedColliders;
        for (const diji::GameObject* object : objects)
            CollectColliders(object, destroyedColliders);

        for (diji::Collider* collider : destroyedColliders)
            m_EnemyColliders.erase(collider);

        for (diji::GameObject* object : objects)
        {
            object->SetActive(false);
            object->Destroy();
        }
    }
    std::erase_if(m_LevelSegments, [layoutColumn](const LevelSegment& segment) { return segment.firstColumn >= layoutColumn; });

    m_Cols = 0;
    for (const auto& [firstColumn, endColumn] : m_LevelLayout)
        m_Cols += endColumn - firstColumn;

    m_LevelInfo.assign(static_cast<size_t>(m_Rows) * m_Cols, tileIds::EMPTY);
    for (int row = 0; row < m_Rows; ++row)
    {
        for (int col = 0; col < m_Cols; ++col)
            m_LevelInfo[row * m_Cols + col] = m_SourceLevelInfo[row * m_SourceCols + GetSourceColumn(col)];
    }

    std::vector segmentStarts{ layoutColumn };
    for (const MazeLoopInfo& mazeLoop : m_SegmentedMapInfo.mazeLoops)
    {
        for (const int triggerColumn : GetMazeLoopTriggerColumns(mazeLoop.triggerColumn))
        {
            if (triggerColumn > layoutColumn)
                segmentStarts.push_back(triggerColumn);
        }
    }
    std::ranges::sort(segmentStarts);
    const auto [duplicatesBegin, duplicatesEnd] = std::ranges::unique(segmentStarts);
    segmentStarts.erase(duplicatesBegin, duplicatesEnd);

    for (size_t index = 0; index < segmentStarts.size(); ++index)
        BuildLevelSegment(segmentStarts[index], index + 1 < segmentStarts.size() ? segmentStarts[index + 1] : m_Cols);
}

void superMarioBros::GameManager::BuildLevelSegment(const int firstColumn, const int endColumn)
{
    const int columns = endColumn - firstColumn;
    const auto isInSegment = [firstColumn, endColumn](const int layoutColumn) { return layoutColumn >= firstColumn && layoutColumn < endColumn; };

    std::vector<TileId> segmentInfo;
    segmentInfo.reserve(static_cast<size_t>(m_Rows) * columns);
    for (int row = 0; row < m_Rows; ++row)
    {
        for (int col = firstColumn; col < endColumn; ++col)
            segmentInfo.push_back(m_LevelInfo[row * m_Cols + col]);
    }

    std::vector<PlatformInfo> platforms;
    for (const PlatformInfo& platform : m_SegmentedMapInfo.platforms)
    {
        for (const int layoutColumn : GetLayoutColumns(platform.cell.x))
        {
            if (isInSegment(layoutColumn) == false)
                continue;

            PlatformInfo segmentPlatform = platform;
            segmentPlatform.cell.x = layoutColumn - firstColumn;
            platforms.push_back(segmentPlatform);
        }
    }

    std::vector<BalanceLiftInfo> balanceLifts;
    for (const auto& [left, right] : m_SegmentedMapInfo.balanceLifts)
    {
        for (const int layoutColumn : GetLayoutColumns(left.x))
        {
            if (isInSegment(layoutColumn) == false)
                continue;

            const int rightColumn = layoutColumn + right.x - left.x;
            if (isInSegment(rightColumn) == false)
                throw std::runtime_error(std::format("Balance lift at column {} is split by a maze loop in level {}.", left.x, m_SegmentedMapInfo.file));

            balanceLifts.push_back(BalanceLiftInfo
            {
                .left = sf::Vector2i{ layoutColumn - firstColumn, left.y },
                .right = sf::Vector2i{ rightColumn - firstColumn, right.y }
            });
        }
    }

    std::vector<FireBarInfo> fireBars;
    for (const FireBarInfo& fireBar : m_SegmentedMapInfo.fireBars)
    {
        for (const int layoutColumn : GetLayoutColumns(fireBar.cell.x))
        {
            if (isInSegment(layoutColumn) == false)
                continue;

            FireBarInfo segmentFireBar = fireBar;
            segmentFireBar.cell.x = layoutColumn - firstColumn;
            fireBars.push_back(segmentFireBar);
        }
    }

    const diji::GameObject* segmentWorld = WorldBuilder::CreateWorld(segmentInfo, m_Rows, columns, firstColumn, platforms, balanceLifts, fireBars, m_SegmentedMapInfo.theme, m_SegmentedMapInfo.bowserDisguise, m_SegmentedMapInfo.hardMode, m_SegmentedMapInfo.bowserAttack);
    for (const WarpInfo& warp : m_SegmentedMapInfo.warps)
    {
        for (const int layoutColumn : GetLayoutColumns(warp.entrance.cell.x))
        {
            if (isInSegment(layoutColumn) == false)
                continue;

            const sf::Vector2i segmentCell{ layoutColumn - firstColumn, warp.entrance.cell.y };
            WorldBuilder::SpawnWarpEntrance(segmentWorld, segmentCell, warp.entrance.direction, segmentInfo, columns, firstColumn, warp.targetMap, warp.targetLevel);
        }
    }

    LevelSegment segment{ .firstColumn = firstColumn };
    const std::vector<diji::Transform*> segmentChildren = segmentWorld->GetRootComponent()->GetChildren();
    for (const diji::Transform* childTransform : segmentChildren)
    {
        diji::GameObject* object = childTransform->GetGameObject();
        object->AttachToObject(m_WorldGameObject, true);
        segment.objects.push_back(object);
    }
    segmentWorld->Destroy();

    for (const MazeLoopInfo& mazeLoop : m_SegmentedMapInfo.mazeLoops)
    {
        for (const int triggerColumn : GetMazeLoopTriggerColumns(mazeLoop.triggerColumn))
        {
            if (triggerColumn != firstColumn)
                continue;

            auto go = std::make_unique<diji::GameObject>();
            go->AddComponent<MazeLoop>(mazeLoop, triggerColumn);
            diji::GameObject* object = diji::SceneManager::GetInstance().SpawnGameObject("mazeLoop", std::move(go), sf::Vector2f{ 0.0f, 0.0f });
            object->AttachToObject(m_WorldGameObject, true);
            segment.objects.push_back(object);
        }
    }

    m_LevelSegments.push_back(std::move(segment));
}

void superMarioBros::GameManager::LoadLevel(const std::string& levelFilePath)
{
    DestroyWorld();

    diji::TimerManager::GetInstance().DelayUntilNextTick([&]
    {
        ReadLevelInfo(std::format("../SuperMarioBros/Resources/levels/{}", levelFilePath));  //todo:  literal string
        CreateWorld();
    });
}

void superMarioBros::GameManager::DestroyWorld()
{
    UnloadBonusArea();

    if (m_WorldGameObject == nullptr) return;

    m_WorldGameObject->Destroy();
    m_WorldGameObject = nullptr;
    m_EnemyColliders = std::unordered_set<diji::Collider*>();
    m_ActiveFrenzy = EnemyFrenzy::None;
}

void superMarioBros::GameManager::UnloadBonusArea()
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    auto* cameraComp = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();

    if (m_IsInBonusArea || cameraComp->IsCameraPositionForced())
    {
        cameraComp->ReleaseForcedCameraPosition();
        if (m_IsInBonusArea)
            RestoreLevelCamera();
        sceneManager.GetGameObject("B_BonusAreaBackground")->GetComponent<diji::Render>()->DisableRender();
        sceneManager.GetGameObject("B_Background")->GetComponent<diji::Render>()->EnableRender();
        ApplyBackground(m_LevelBackground);
    }

    if (m_BonusAreaWorldGameObject)
        m_BonusAreaWorldGameObject->Destroy();

    ResetBonusArea();
}

void superMarioBros::GameManager::BuildEditorWorld(const std::vector<TileId>& levelInfo)
{
    m_LevelLayout.clear();
    m_LevelInfo = levelInfo;
    m_Rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    m_Cols = static_cast<int>(m_LevelInfo.size()) / m_Rows;
    CreateWorld();
}

void superMarioBros::GameManager::PrepareLevelTest(const sf::Vector2i& startCell)
{
    ResetPlayerInfo();
    BulletBill::ResetCannonBulletCount();
    m_CurrentPlayerState = PlayerHealthState::Small;
    m_LastPlayerState = PlayerHealthState::Small;
    m_TotalFireballsInLevel = 0;
    m_StartPosition = static_cast<sf::Vector2u>(static_cast<sf::Vector2f>(startCell) * GameData::GetInstance().GetWorldData().tileSize);
}

void superMarioBros::GameManager::CreateWorld()
{
    CreateEmptyWorld();
    LevelEditorManager::GetInstance().SetLevelInfo(m_LevelInfo);
    OnNewLevelLoadedEvent.Broadcast();
}

void superMarioBros::GameManager::EmptyLevel()
{
    if (m_WorldGameObject)
    {
        m_WorldGameObject->Destroy();
        m_WorldGameObject = nullptr;
        m_EnemyColliders = std::unordered_set<diji::Collider*>();
        m_ActiveFrenzy = EnemyFrenzy::None;
        CreateEmptyWorld();
    }
    m_Rows = 0;
    m_Cols = 0;
    OnNewLevelLoadedEvent.Broadcast();
}

void superMarioBros::GameManager::SwitchToNextScene()
{
    ClearListeners();
    
    if (m_ShouldPlayTransition)
        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::TransitionToNextLevel));
    else
        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::Level));
}

void superMarioBros::GameManager::SetLevelCleared()
{
    if (m_IsLevelAlreadyCleared) return;
    m_IsLevelAlreadyCleared = true;
    
    SavePlayerState();
    ++m_PlayerInfo.currentLevel;
    m_PlayerInfo.checkPointActivated = false;
    const int nextLevelIndex = m_PlayerInfo.currentLevel - 1;
    m_ShouldPlayTransition = nextLevelIndex < static_cast<int>(m_Levels.size()) && m_Levels[nextLevelIndex].hasTransition;

    OnLevelClearedEvent.Broadcast();
    ResetLevel(false);
}

void superMarioBros::GameManager::ResetLevel(const bool playerDied)
{
    m_EnemyColliders = std::unordered_set<diji::Collider*>();
    m_ActiveFrenzy = EnemyFrenzy::None;

    if (playerDied)
    {
        m_CurrentPlayerState = PlayerHealthState::Small;
        m_LastPlayerState = PlayerHealthState::Small;
    }

    if (LevelEditorManager::GetInstance().IsPlayTesting())
    {
        m_TotalFireballsInLevel = 0;
        LevelEditorManager::GetInstance().RestartPlayTest();
        return;
    }

    ClearListeners();
        
    if (m_PlayerInfo.totalLives == 0)
        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::GameOver));
    else
        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::LivesDisplayMenu));

    if (m_PlayerInfo.currentLevel > static_cast<int>(m_Levels.size()))
    {
        // trigger end screen?
        SaveHighScoreToFile();

        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::StartMenu));
        ResetPlayerInfo();
        m_ShouldPlayTransition = false;
        m_CurrentPlayerState = PlayerHealthState::Small;
        m_LastPlayerState = PlayerHealthState::Small;
    }
    
    m_TotalFireballsInLevel = 0;
}

void superMarioBros::GameManager::SwitchCurrentPlayerState()
{
    if (m_CurrentPlayerState == PlayerHealthState::Small)
        m_CurrentPlayerState = PlayerHealthState::Big;
    else
        m_CurrentPlayerState = PlayerHealthState::Small;
}

void superMarioBros::GameManager::SavePlayerState()
{
    const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar")->GetComponent<PlayerCharacter>();

    if (player->IsSmallMario())
    {
        m_LastPlayerState = PlayerHealthState::Small;
        return;
    }

    if (player->IsFireMario())
    {
        m_LastPlayerState = PlayerHealthState::Fire;
        return;
    }

    m_LastPlayerState = PlayerHealthState::Big;
}

void superMarioBros::GameManager::SpawnPointsText(const sf::Vector2f& position, const std::string& score)
{
    const sf::Vector2f screenPos = diji::SceneManager::GetInstance().GetScreenPosition(position);
    // screenPos.y += static_cast<float>(window::VIEWPORT.y) * 0.5f;
    auto pointsText = std::make_unique<diji::GameObject>();
    pointsText->SetObjectPosition(screenPos);
    pointsText->AddComponent<diji::TextComp>(score, "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    pointsText->GetComponent<diji::TextComp>()->GetText().setCharacterSize(18);
    pointsText->AddComponent<diji::Render>();
    pointsText->AddComponent<PointsBehaviour>();

    diji::SceneManager::GetInstance().OverwriteCanvasObject("ZZ_pointsText", std::move(pointsText), screenPos);
}

void superMarioBros::GameManager::ApplyBackground(const std::string& background)
{
    auto* backgroundRendererComp = diji::SceneManager::GetInstance().GetGameObject("A_StaticBackground")->GetComponent<CustomBackgroundRenderer>();

    const BackgroundData& backgroundData = GameData::GetInstance().GetBackgroundData(background);
    diji::Renderer::GetInstance().SetBackgroundColor(backgroundData.clearColor);
    if (backgroundData.hasTexture == false)
    {
        backgroundRendererComp->DisableRender();
        return;
    }

    backgroundRendererComp->SetBackgroundTexture("graphics/" + backgroundData.texture);
    backgroundRendererComp->SetVerticalOffset(backgroundData.offsetY);
    backgroundRendererComp->EnableRender();
}

void superMarioBros::GameManager::AddLife()
{
    ++m_PlayerInfo.totalLives;
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_1-up.wav", false);
}

void superMarioBros::GameManager::ReturnToMainMenu()
{
    diji::PauseSingleton::GetInstance().SetIsPaused(false);
    diji::ServiceLocator::GetSoundSystem().StopMusic();
    SaveHighScoreToFile();
    ClearListeners();
    ResetPlayerInfo();
    m_ShouldPlayTransition = false;
    m_CurrentPlayerState = PlayerHealthState::Small;
    m_LastPlayerState = PlayerHealthState::Small;
    m_TotalFireballsInLevel = 0;
    diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::StartMenu));
}

void superMarioBros::GameManager::ResetPlayerInfo()
{
    m_PlayerInfo.totalLives = 3;
    m_PlayerInfo.totalCoins = 0;
    m_PlayerInfo.totalScore = 0;
    m_PlayerInfo.currentLevel = 1;
    m_PlayerInfo.checkPointActivated = false;
}

int superMarioBros::GameManager::GetHighScoreFromFile() const
{
    std::ifstream file(m_HighScoreFileName);
    if (file.is_open() == false)
        throw std::runtime_error("Could not open high score file: " + m_HighScoreFileName);

    int highScore = 0;
    file >> highScore;
    // if (!file.good())
    //     throw std::runtime_error("Error reading high score from file: " + m_HighScoreFileName);

    file.close();
    return highScore;
}

void superMarioBros::GameManager::SaveHighScoreToFile() const
{
    // todo: I can probably optimize this by reading it at the start of the program and keeping track of the high score until the end of the program avoiding file I/O multiple times
    const int currentHigh = GetHighScoreFromFile();
    if (m_PlayerInfo.totalScore <= currentHigh)
        return;

    std::ofstream file(m_HighScoreFileName, std::ios::trunc);
    if (file.is_open() == false)
        throw std::runtime_error("Could not open high score file: " + m_HighScoreFileName);


    file << m_PlayerInfo.totalScore;
    file.close();
}

void superMarioBros::GameManager::CreateEmptyWorld()
{
    m_WorldGameObject = diji::SceneManager::GetInstance().SpawnGameObject("WorldLevel", std::make_unique<diji::GameObject>(), sf::Vector2f{ 0.0f, 0.0f });
}

std::vector<const diji::GameObject*> superMarioBros::GameManager::PlaceNewItem(const int x, const int y, const TileId itemID) const
{
    const MapInfo& mapInfo = LevelEditorManager::GetInstance().GetCurrentMapInfo();
    return WorldBuilder::CreateTileObject(m_WorldGameObject, y, x, itemID, mapInfo.theme, mapInfo.bowserDisguise, mapInfo.hardMode, mapInfo.bowserAttack);
}

const diji::GameObject* superMarioBros::GameManager::PlaceFireBar(const FireBarInfo& fireBarInfo) const
{
    return WorldBuilder::SpawnFireBar(m_WorldGameObject, fireBarInfo);
}

const diji::GameObject* superMarioBros::GameManager::PlaceNewPlatform(const int x, const int y, const int width, const PlatformInfo* platformInfo, const TileId tileId) const
{
    return WorldBuilder::CreatePlatform(m_WorldGameObject, y, x, width, platformInfo, tileId, LevelEditorManager::GetInstance().GetCurrentMapInfo().hardMode);
}

void superMarioBros::GameManager::AttachToWorldObject(const diji::GameObject* object) const
{
    object->AttachToObject(m_WorldGameObject, true);
}

void superMarioBros::GameManager::ApplyLevelCameraBounds(const int cols)
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    auto* camera = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();

    sf::FloatRect levelBounds = worldData.arenaBounds;
    levelBounds.size.x = std::max(static_cast<float>(cols) * worldData.tileSize, camera->GetCameraView().getSize().x);
    camera->SetLevelBoundaries(levelBounds);

    if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
    {
        if (auto* cameraClamping = player->GetComponent<CameraClamping>())
            cameraClamping->SetArena(levelBounds);
    }
}

std::string superMarioBros::GameManager::GetAreaMusic(const MapInfo& mapInfo)
{
    if (mapInfo.music.empty() == false)
        return mapInfo.music;

    const GameData& gameData = GameData::GetInstance();
    const std::string& backgroundMusic = gameData.GetBackgroundData(mapInfo.background).music;
    return backgroundMusic.empty() ? gameData.GetThemeMusic(mapInfo.theme) : backgroundMusic;
}

int superMarioBros::GameManager::GetCameraLockColumns(const std::vector<TileId>& levelInfo, const int cols)
{
    if (cols <= 0)
        return cols;

    const auto it = std::ranges::find(levelInfo, tileIds::AXE);
    if (it == levelInfo.end())
        return cols;

    const int axeCol = static_cast<int>(it - levelInfo.begin()) % cols;
    return std::min(cols, axeCol + 1 + GameData::GetInstance().GetCastleEndingData().cameraLockTilesPastAxe);
}

void superMarioBros::GameManager::ApplyTileTheme(const std::string& tileLayerName, const AreaTheme theme)
{
    if (const diji::GameObject* tileLayer = diji::SceneManager::GetInstance().GetGameObject(tileLayerName))
        tileLayer->GetComponent<diji::Sprite>()->SetTexture(WorldBuilder::GetThemedTexture("graphics/tiles_sheet.png", theme));
}

void superMarioBros::GameManager::TriggerWarp(const diji::Directions direction, const std::string& targetMap, const std::string& targetLevel)
{
    m_PendingWarpLevel = targetLevel;

    const bool isExitWarp = targetMap.empty() == false && GetMapInfo(targetMap).type == MapType::Exit;
    m_PendingExitMap = isExitWarp ? targetMap : std::string{};

    const bool isBonusWarp = m_IsInBonusArea == false && targetMap.empty() == false && GetMapInfo(targetMap).type == MapType::Bonus;
    m_IsVineWarp = isBonusWarp && direction == diji::Directions::Up;
    if (isBonusWarp)
    {
        const auto warp = std::ranges::find(m_CurrentWarps, targetMap, &WarpInfo::targetMap);
        if (warp != m_CurrentWarps.end())
        {
            diji::TimerManager::GetInstance().DelayUntilNextTick([this, bonusWarp = *warp]
            {
                LoadBonusAreaForWarp(bonusWarp);
            });
        }
    }

    OnBonusAreaTriggeredEvent.Broadcast(direction);
}

void superMarioBros::GameManager::WarpToLevel()
{
    const std::string levelName = std::exchange(m_PendingWarpLevel, std::string{});

    if (LevelEditorManager::GetInstance().IsPlayTesting())
    {
        ResetLevel(false);
        return;
    }

    const auto level = std::ranges::find(m_Levels, levelName, &LevelEntry::name);
    if (level == m_Levels.end())
        throw std::runtime_error("Warp zone level is not in the levels list: " + levelName);

    SavePlayerState();
    m_PlayerInfo.currentLevel = static_cast<int>(level - m_Levels.begin()) + 1;
    m_PlayerInfo.checkPointActivated = false;

    OnLevelClearedEvent.Broadcast();
    ResetLevel(false);
}

void superMarioBros::GameManager::PlayAreaMusic() const
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_IsInBonusArea ? m_BonusAreaMusic : m_LevelMusic, true);
}

void superMarioBros::GameManager::HideCurrentArea() const
{
    const auto& sceneManager = diji::SceneManager::GetInstance();

    if (m_PendingExitMap.empty() == false)
    {
        m_WorldGameObject->SetActive(false);
        sceneManager.GetGameObject("B_Background")->GetComponent<diji::Render>()->DisableRender();
        ApplyBackground("black");
        return;
    }

    if (m_IsInBonusArea)
    {
        m_BonusAreaWorldGameObject->SetActive(false);
        sceneManager.GetGameObject("B_BonusAreaBackground")->GetComponent<diji::Render>()->DisableRender();
        return;
    }

    auto* camera = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const float bonusAreaLeft = static_cast<float>(m_BonusAreaColumnOffset) * tileSize;
    const float viewWidth = camera->GetCameraView().getSize().x;
    const float bonusAreaViewWidth = m_IsBonusAreaCameraLocked ? std::max(static_cast<float>(m_BonusAreaCols) * tileSize, viewWidth) : viewWidth;
    camera->ForceCameraPosition(sf::Vector2f{ bonusAreaLeft + bonusAreaViewWidth * 0.5f, camera->GetCameraView().getCenter().y });

    ApplyBackground(m_BonusAreaBackground);
    sceneManager.GetGameObject("B_Background")->GetComponent<diji::Render>()->DisableRender();
}

superMarioBros::AreaArrival superMarioBros::GameManager::ShowNextArea()
{
    const auto& sceneManager = diji::SceneManager::GetInstance();

    if (m_PendingExitMap.empty() == false)
    {
        const std::string exitMap = std::exchange(m_PendingExitMap, std::string{});
        return LoadExitArea(exitMap);
    }

    m_IsInBonusArea = m_IsInBonusArea == false;

    if (m_IsInBonusArea)
    {
        m_BonusAreaWorldGameObject->SetActive(true);
        sceneManager.GetGameObject("B_BonusAreaBackground")->GetComponent<diji::Render>()->EnableRender();
        PlayAreaMusic();
        EnterBonusAreaCamera();

        if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
        {
            auto* broadcastPlayerPosition = player->GetComponent<BroadcastPlayerPosition>();
            m_SavedLevelMilestone = broadcastPlayerPosition->GetLastMilestone();
            broadcastPlayerPosition->ResetMilestones(m_BonusAreaColumnOffset - GameData::GetInstance().GetWorldData().enemyActivationDistance);
        }

        AreaArrival arrival = m_BonusAreaArrival;
        arrival.isClimbingVine = m_IsVineWarp;
        return arrival;
    }

    m_IsVineWarp = false;

    sceneManager.GetMainCamera()->GetComponent<diji::Camera>()->ReleaseForcedCameraPosition();
    RestoreLevelCamera();

    if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
        player->GetComponent<BroadcastPlayerPosition>()->RestoreMilestone(m_SavedLevelMilestone);

    ApplyBackground(m_LevelBackground);
    sceneManager.GetGameObject("B_Background")->GetComponent<diji::Render>()->EnableRender();
    PlayAreaMusic();

    return m_BonusAreaReturn;
}

void superMarioBros::GameManager::EnterBonusAreaCamera()
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    auto* camera = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();
    camera->ReleaseForcedCameraPosition();

    const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar");
    if (player == nullptr) return;

    auto* cameraClamping = player->GetComponent<CameraClamping>();
    if (cameraClamping == nullptr) return;

    m_SavedLevelCameraArena = cameraClamping->GetArena();
    m_SavedLevelCameraProgress = cameraClamping->GetProgress();

    sf::FloatRect bonusAreaBounds = worldData.arenaBounds;
    bonusAreaBounds.position.x = static_cast<float>(m_BonusAreaColumnOffset) * worldData.tileSize;
    bonusAreaBounds.size.x = std::max(static_cast<float>(m_BonusAreaCols) * worldData.tileSize, camera->GetCameraView().getSize().x);

    camera->SetLevelBoundaries(bonusAreaBounds);
    cameraClamping->SetArena(bonusAreaBounds);
    cameraClamping->SetProgress(bonusAreaBounds.position.x);

    if (m_IsBonusAreaCameraLocked)
        camera->ForceCameraPosition(sf::Vector2f{ bonusAreaBounds.position.x + bonusAreaBounds.size.x * 0.5f, camera->GetCameraView().getCenter().y });
}

void superMarioBros::GameManager::RestoreLevelCamera() const
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar");
    if (player == nullptr) return;

    auto* cameraClamping = player->GetComponent<CameraClamping>();
    if (cameraClamping == nullptr) return;

    cameraClamping->SetArena(m_SavedLevelCameraArena);
    cameraClamping->SetProgress(m_SavedLevelCameraProgress);
    sceneManager.GetMainCamera()->GetComponent<diji::Camera>()->SetLevelBoundaries(m_SavedLevelCameraArena);
}

superMarioBros::AreaArrival superMarioBros::GameManager::LoadExitArea(const std::string& mapName)
{
    const MapInfo& exitMapInfo = GetMapInfo(mapName);

    if (exitMapInfo.arrival.has_value() == false)
        throw std::runtime_error(std::format("Exit map {} does not have an arrival position defined.", exitMapInfo.file));

    UnloadBonusArea();
    if (m_WorldGameObject != nullptr)
        m_WorldGameObject->Destroy();
    m_EnemyColliders = std::unordered_set<diji::Collider*>();
    m_ActiveFrenzy = EnemyFrenzy::None;

    m_LevelBackground = exitMapInfo.background;
    m_CastleWalls = exitMapInfo.castleWalls;
    m_BackgroundCovers = exitMapInfo.backgroundCovers;
    m_LevelTheme = exitMapInfo.theme;
    m_LevelMusic = GetAreaMusic(exitMapInfo);
    ReadLevelInfo(MAPS_PATH + exitMapInfo.file);
    RemoveHardEnemies(m_LevelInfo, m_Cols, exitMapInfo);
    ApplyLevelCameraBounds(GetCameraLockColumns(m_LevelInfo, m_Cols));
    if (exitMapInfo.mazeLoops.empty())
        m_WorldGameObject = WorldBuilder::CreateWorld(m_LevelInfo, m_Rows, m_Cols, 0, exitMapInfo.platforms, exitMapInfo.balanceLifts, exitMapInfo.fireBars, exitMapInfo.theme, exitMapInfo.bowserDisguise, exitMapInfo.hardMode, exitMapInfo.bowserAttack);
    else
        BuildLevelSegments(m_LevelInfo, exitMapInfo);
    LoadWarps(m_WorldGameObject, exitMapInfo);
    ApplyTileTheme("B_Background", exitMapInfo.theme);
    m_WorldGameObject->SetActive(false);
    OnNewLevelLoadedEvent.Broadcast();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        player->GetComponent<CameraClamping>()->ResetProgress();

    auto* camera = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>();
    camera->ForceCameraPosition(sf::Vector2f{ camera->GetCameraView().getSize().x * 0.5f, camera->GetCameraView().getCenter().y });

    diji::TimerManager::GetInstance().DelayUntilNextTick([this, isCameraLocked = exitMapInfo.lockCamera]
    {
        RevealExitArea(isCameraLocked);
    });
    
    const auto& [cell, exitType] = exitMapInfo.arrival.value();
    return AreaArrival{ .position = WorldBuilder::GetWarpArrivalPosition(cell, exitType), .exitType = exitType };
}

void superMarioBros::GameManager::RevealExitArea(const bool isCameraLocked) const
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    if (isCameraLocked == false)
        sceneManager.GetMainCamera()->GetComponent<diji::Camera>()->ReleaseForcedCameraPosition();

    m_WorldGameObject->SetActive(true);
    for (const diji::Transform* childTransform : m_WorldGameObject->GetRootComponent()->GetChildren())
    {
        diji::GameObject* child = childTransform->GetGameObject();
        if (child->GetComponent<BaseEnemy>() != nullptr)
            child->SetActive(false);
    }

    sceneManager.GetGameObject("B_Background")->GetComponent<diji::Render>()->EnableRender();
    ApplyBackground(m_LevelBackground);
    PlayAreaMusic();

    if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
    {
        player->GetComponent<BroadcastPlayerPosition>()->ResetMilestones();
        player->GetComponent<PlayerCharacter>()->LinkLevelObjects();
    }
}

void superMarioBros::GameManager::ResetBonusArea()
{
    m_IsInBonusArea = false;
    m_BonusAreaWorldGameObject = nullptr;
    m_BonusAreaInfo = std::vector<TileId>();
    m_BonusAreaRows = 0;
    m_BonusAreaCols = 0;
}

void superMarioBros::GameManager::LoadBonusArea(const WarpInfo& warp)
{
    const MapInfo& bonusMapInfo = GetMapInfo(warp.targetMap);

    if (bonusMapInfo.arrival.has_value() == false) // todo: handle theses errors differently such that it does safe default back to menu or something instead of crash.
        throw std::runtime_error(std::format("Bonus map {} does not have an arrival position defined.", bonusMapInfo.file));

    m_IsBonusAreaDropZone = bonusMapInfo.dropZoneMarker.has_value();
    m_IsBonusAreaCameraLocked = bonusMapInfo.lockCamera;
    if (bonusMapInfo.exit.has_value() == false && m_IsBonusAreaDropZone == false)
        throw std::runtime_error(std::format("Bonus map {} has neither an exit nor a drop zone marker.", bonusMapInfo.file));

    if (warp.returnPoint.has_value() == false)
        throw std::runtime_error(std::format("Warp to bonus map {} does not have a return point defined.", warp.targetMap));

    m_BonusAreaBackground = bonusMapInfo.background;
    m_BonusAreaCastleWalls = bonusMapInfo.castleWalls;
    m_BonusAreaBackgroundCovers = bonusMapInfo.backgroundCovers;
    m_BonusAreaTheme = bonusMapInfo.theme;
    m_BonusAreaMusic = GetAreaMusic(bonusMapInfo);
    ReadLevelFile(MAPS_PATH + bonusMapInfo.file, m_BonusAreaInfo, m_BonusAreaRows, m_BonusAreaCols);
    RemoveHardEnemies(m_BonusAreaInfo, m_BonusAreaCols, bonusMapInfo);
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    m_BonusAreaColumnOffset = std::min(worldData.bonusAreaColumnOffset, -(m_BonusAreaCols + worldData.bonusAreaGapColumns));

    m_BonusAreaWorldGameObject = WorldBuilder::CreateWorld(m_BonusAreaInfo, m_BonusAreaRows, m_BonusAreaCols, m_BonusAreaColumnOffset, bonusMapInfo.platforms, bonusMapInfo.balanceLifts, bonusMapInfo.fireBars, bonusMapInfo.theme, bonusMapInfo.bowserDisguise, bonusMapInfo.hardMode, bonusMapInfo.bowserAttack);
    ApplyTileTheme("B_BonusAreaBackground", bonusMapInfo.theme);
    if (bonusMapInfo.exit.has_value())
        WorldBuilder::SpawnWarpEntrance(m_BonusAreaWorldGameObject, bonusMapInfo.exit.value().cell, bonusMapInfo.exit.value().direction, m_BonusAreaInfo, m_BonusAreaCols, m_BonusAreaColumnOffset);
    for (const WarpInfo& bonusWarp : bonusMapInfo.warps)
    {
        if (bonusWarp.targetLevel.empty())
            throw std::runtime_error(std::format("Bonus map {} has a warp that is not a warp zone pipe, only warp zone pipes are supported in bonus areas.", bonusMapInfo.file));

        WorldBuilder::SpawnWarpEntrance(m_BonusAreaWorldGameObject, bonusWarp.entrance.cell, bonusWarp.entrance.direction, m_BonusAreaInfo, m_BonusAreaCols, m_BonusAreaColumnOffset, {}, bonusWarp.targetLevel);
    }
    WorldBuilder::SpawnWarpZoneTexts(m_BonusAreaWorldGameObject, bonusMapInfo.warps, m_BonusAreaColumnOffset, true);
    m_BonusAreaWorldGameObject->SetActive(false);

    m_BonusAreaArrival = AreaArrival{ .position = WorldBuilder::GetWarpArrivalPosition(bonusMapInfo.arrival.value().cell, bonusMapInfo.arrival.value().exitType, m_BonusAreaColumnOffset), .exitType = bonusMapInfo.arrival.value().exitType };
    const auto& [cell, exitType] = warp.returnPoint.value();
    m_BonusAreaReturn = AreaArrival{ .position = WorldBuilder::GetWarpArrivalPosition(cell, exitType), .exitType = exitType };
}

void superMarioBros::GameManager::LinkVineWarp(const diji::GameObject* world, const sf::Vector2i& cell, const std::string& targetMap)
{
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    for (const diji::Transform* childTransform : world->GetRootComponent()->GetChildren())
    {
        auto* vineBlock = childTransform->GetGameObject()->GetComponent<VineBlock>();
        if (vineBlock == nullptr)
            continue;

        const sf::Vector2f position = childTransform->GetGameObject()->GetRootComponent()->GetWorldPosition();
        const sf::Vector2i blockCell{ static_cast<int>(std::floor(position.x / tileSize)), static_cast<int>(std::floor(position.y / tileSize)) };
        if (blockCell == cell)
            vineBlock->SetWarpTargetMap(targetMap);
    }
}

void superMarioBros::GameManager::LoadBonusAreaForWarp(const WarpInfo& warp)
{
    if (m_BonusAreaWorldGameObject)
        m_BonusAreaWorldGameObject->Destroy();

    ResetBonusArea();
    LoadBonusArea(warp);

    const auto& sceneManager = diji::SceneManager::GetInstance();
    sceneManager.GetGameObject("B_BonusAreaBackground")->GetComponent<BackgroundHandler>()->LoadBonusAreaTiles();

    if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
    {
        auto* playerCollider = player->GetComponent<diji::Collider>();
        for (const diji::Collider* enemyCollider : m_EnemyColliders)
            playerCollider->OverlapCollider(enemyCollider);
    }
}

std::string superMarioBros::GameManager::GetCurrentLevelName()
{
    if (m_Levels.empty())
        LoadLevelData();

    const int levelIndex = m_PlayerInfo.currentLevel - 1;
    if (levelIndex < 0 || levelIndex >= static_cast<int>(m_Levels.size()))
        return "";

    return m_Levels[levelIndex].name;
}

void superMarioBros::GameManager::LoadLevelData()
{
    auto [transitionMap, levels, maps] = LevelData::Load();

    m_TransitionMapName = std::move(transitionMap);
    m_Levels = std::move(levels);
    m_Maps = std::move(maps);
}

const superMarioBros::MapInfo& superMarioBros::GameManager::GetMapInfo(const std::string& mapName) const
{
    const auto it = m_Maps.find(mapName);
    if (it == m_Maps.end())
        throw std::runtime_error("Map not found in level data: " + mapName);

    return it->second;
}

const superMarioBros::LevelEntry& superMarioBros::GameManager::GetCurrentLevelEntry() const
{
    const int levelIndex = m_PlayerInfo.currentLevel - 1;
    if (levelIndex < 0 || levelIndex >= static_cast<int>(m_Levels.size()))
        throw std::runtime_error("Invalid Level.");

    return m_Levels[levelIndex];
}

void superMarioBros::GameManager::ReadLevelInfo(const std::string& filepath)
{
    m_LevelLayout.clear();
    ReadLevelFile(filepath, m_LevelInfo, m_Rows, m_Cols);
}

std::vector<bool> superMarioBros::GameManager::GetCastleWallColumns() const
{
    if (m_LevelLayout.empty())
        return BuildCastleWallColumns(m_CastleWalls, m_Cols);

    const std::vector<bool> sourceCastleWallColumns = BuildCastleWallColumns(m_CastleWalls, m_SourceCols);
    std::vector<bool> castleWallColumns(static_cast<size_t>(std::max(m_Cols, 0)), false);
    for (int column = 0; column < m_Cols; ++column)
        castleWallColumns[static_cast<size_t>(column)] = sourceCastleWallColumns[static_cast<size_t>(GetSourceColumn(column))];

    return castleWallColumns;
}

std::vector<superMarioBros::TileId> superMarioBros::GameManager::GetBackgroundCoverTiles() const
{
    if (m_LevelLayout.empty())
        return BuildBackgroundCoverTiles(m_BackgroundCovers, m_Rows, m_Cols);

    const std::vector<TileId> sourceCoverTiles = BuildBackgroundCoverTiles(m_BackgroundCovers, m_Rows, m_SourceCols);
    std::vector<TileId> coverTiles(static_cast<size_t>(std::max(m_Rows * m_Cols, 0)), tileIds::EMPTY);
    for (int row = 0; row < m_Rows; ++row)
    {
        for (int column = 0; column < m_Cols; ++column)
            coverTiles[static_cast<size_t>(row * m_Cols + column)] = sourceCoverTiles[static_cast<size_t>(row * m_SourceCols + GetSourceColumn(column))];
    }

    return coverTiles;
}

std::vector<superMarioBros::TileId> superMarioBros::GameManager::BuildBackgroundCoverTiles(const std::vector<BackgroundCoverInfo>& backgroundCovers, const int rows, const int cols)
{
    std::vector<TileId> coverTiles(static_cast<size_t>(std::max(rows * cols, 0)), tileIds::EMPTY);
    for (const auto& [cell, tile] : backgroundCovers)
    {
        if (cell.x >= 0 && cell.x < cols && cell.y >= 0 && cell.y < rows)
            coverTiles[static_cast<size_t>(cell.y * cols + cell.x)] = tile;
    }

    return coverTiles;
}

std::vector<bool> superMarioBros::GameManager::BuildCastleWallColumns(const std::vector<CastleWallInfo>& castleWalls, const int cols)
{
    std::vector<bool> castleWallColumns(static_cast<size_t>(std::max(cols, 0)), false);
    for (const auto& [firstColumn, lastColumn] : castleWalls)
    {
        for (int column = std::max(firstColumn, 0); column <= lastColumn && column < cols; ++column)
            castleWallColumns[static_cast<size_t>(column)] = true;
    }

    return castleWallColumns;
}

void superMarioBros::GameManager::RemoveHardEnemies(std::vector<TileId>& levelInfo, const int cols, const MapInfo& mapInfo)
{
    if (mapInfo.hardMode)
        return;

    for (const sf::Vector2i& cell : mapInfo.hardEnemies)
    {
        const int index = cell.y * cols + cell.x;
        if (cell.x >= 0 && cell.x < cols && index >= 0 && index < static_cast<int>(levelInfo.size()))
            levelInfo[static_cast<size_t>(index)] = tileIds::EMPTY;
    }
}

void superMarioBros::GameManager::ReadLevelFile(const std::string& filepath, std::vector<TileId>& levelInfo, int& rows, int& cols)
{
    std::ifstream file(filepath);
    if (file.is_open() == false)
        throw std::runtime_error("Could not open level file: " + filepath);

    std::string line;
    rows = 0;
    cols = 0;
    levelInfo = std::vector<TileId>();

    while (std::getline(file, line))
    {
        std::istringstream lineStream{ line };
        int colCount = 0;
        int tileId = 0;

        while (lineStream >> tileId)
        {
            if (tileId < 0 || tileId >= tileIds::NONE)
                throw std::runtime_error("Tile id " + std::to_string(tileId) + " out of range in level file: " + filepath);

            levelInfo.push_back(static_cast<TileId>(tileId));
            ++colCount;
        }

        if (lineStream.eof() == false)
            throw std::runtime_error("Invalid tile id on row " + std::to_string(rows) + " in level file: " + filepath);

        if (rows == 0)
            cols = colCount;

        ++rows;
    }


    file.close();
}

void superMarioBros::GameManager::ClearListeners()
{
    OnNewLevelLoadedEvent.ClearAllListeners();
    OnPlayerSwitchedEvent.ClearAllListeners();
    OnScoreAddedEvent.ClearAllListeners();
    OnCoinCollectedEvent.ClearAllListeners();
    OnLevelClearedEvent.ClearAllListeners();
    OnBonusAreaTriggeredEvent.ClearAllListeners();
}
