#include "LevelEditorManager.h"

#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Input/InputManager.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimerManager.h"
#include "GameData.h"
#include "GameManager.h"
#include "../Components/LevelEditor/Selector.h"
#include "../Components/Player/PlayerCharacter.h"
#include "../Core/GameLoader.h"
#include "../Helpers/WorldBuilder.h"

#include <algorithm>
#include <format>
#include <fstream>
#include <ranges>

void superMarioBros::LevelEditorManager::Init()
{
    m_CurrentLevelName = "New Level";
    m_LevelWidth = -1;
    m_LevelInfo.clear();
    m_CurrentMapInfo = MapInfo{};
    m_PendingWarp.reset();
    m_PendingMazeLoop.reset();
    m_PendingCastleWallColumn.reset();
    m_PlayTestExitPosition = sf::Vector2f{ 0.0f, 0.0f };
    m_CoverMode = CoverMode::Everything;
    m_IsPlayTesting = false;
    m_IsReloadingWorld = false;
    GameManager::GetInstance().SetCastleWalls({});
    GameManager::GetInstance().SetBackgroundCovers({});

    ReloadMapList();

    GameManager::GetInstance().CreateEmptyWorld();
    WorldBuilder::Init();
}

void superMarioBros::LevelEditorManager::LoadLevel(const std::string& levelName)
{
    const LevelDataFile levelData = LevelData::Load();
    const auto it = levelData.maps.find(levelName);
    const MapInfo loadedMapInfo = it != levelData.maps.end() ? it->second : MapInfo{};
    GameManager::GetInstance().SetCastleWalls(loadedMapInfo.castleWalls);
    GameManager::GetInstance().SetBackgroundCovers(loadedMapInfo.backgroundCovers);

    GameManager::GetInstance().LoadLevel(m_LevelNameToFileUMap[levelName]);
    m_CurrentLevelName = levelName;

    m_CurrentMapInfo = loadedMapInfo;
    m_PendingWarp.reset();
    m_PendingMazeLoop.reset();
    m_PendingCastleWallColumn.reset();
    GameManager::ApplyBackground(m_CurrentMapInfo.background);
    ApplyEditorTheme(m_CurrentMapInfo.theme);
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::LoadNewLevel()
{
    GameManager::GetInstance().SetCastleWalls({});
    GameManager::GetInstance().SetBackgroundCovers({});
    GameManager::GetInstance().EmptyLevel();
    m_LevelInfo = std::vector<TileId>();
    m_CurrentLevelName = "New Level";
    m_LevelWidth = -1;
    m_CurrentMapInfo = MapInfo{};
    m_PendingWarp.reset();
    m_PendingMazeLoop.reset();
    m_PendingCastleWallColumn.reset();
    GameManager::ApplyBackground(m_CurrentMapInfo.background);
    ApplyEditorTheme(m_CurrentMapInfo.theme);
    OnLevelLoadedEvent.Broadcast();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SaveNewMap(const std::string& levelName, const std::string& levelPath)
{
    m_LevelNameToFileUMap[levelName] = levelPath;
    m_MapTypes[levelName] = m_CurrentMapInfo.type;
    m_CurrentMapInfo.file = levelPath;
    m_CurrentLevelName = levelName;

    LevelData::SaveMapInfo(levelName, m_CurrentMapInfo);

    SaveLevelInfo(LevelData::GetMapSavePath(levelPath));
    LevelData::FlushSavedFiles();
}

void superMarioBros::LevelEditorManager::SaveMap()
{
    SaveNewMap(m_CurrentLevelName, m_LevelNameToFileUMap.contains(m_CurrentLevelName) ? m_LevelNameToFileUMap[m_CurrentLevelName] : m_CurrentLevelName); // todo: add .txt to failstate
}

std::vector<std::string> superMarioBros::LevelEditorManager::GetLevelNames() const
{
    std::vector<std::string> levelNames;
    for (const auto& key : m_LevelNameToFileUMap | std::views::keys)
    {
        levelNames.push_back(key);
    }
    
    return levelNames;
}

std::vector<std::string> superMarioBros::LevelEditorManager::GetMapNames(const MapType type) const
{
    std::vector<std::string> mapNames;
    for (const auto& [mapName, mapType] : m_MapTypes)
    {
        if (mapType == type)
            mapNames.push_back(mapName);
    }

    return mapNames;
}

std::vector<std::string> superMarioBros::LevelEditorManager::GetLevelOrderNames()
{
    std::vector<std::string> levelNames;
    for (const LevelEntry& level : LevelData::Load().levels)
        levelNames.push_back(level.name);

    return levelNames;
}

std::vector<std::string> superMarioBros::LevelEditorManager::GetCustomLevelNames() const
{
    std::vector<std::string> customLevels;
    for (const std::string& mapName : GetMapNames(MapType::Level))
    {
        if (IsCustomLevel(mapName))
            customLevels.push_back(mapName);
    }

    return customLevels;
}

bool superMarioBros::LevelEditorManager::IsCustomLevel(const std::string& mapName) const
{
    const auto it = m_MapTypes.find(mapName);
    return it != m_MapTypes.end() && it->second == MapType::Level && m_CampaignMaps.contains(mapName) == false;
}

void superMarioBros::LevelEditorManager::ReloadMapList()
{
    const LevelDataFile levelData = LevelData::Load();

    m_LevelNameToFileUMap.clear();
    m_MapTypes.clear();
    m_CampaignMaps.clear();

    for (const auto& [mapName, mapInfo] : levelData.maps)
    {
        m_LevelNameToFileUMap[mapName] = mapInfo.file;
        m_MapTypes[mapName] = mapInfo.type;
    }

    m_CampaignMaps.insert(levelData.transitionMap);
    for (const LevelEntry& level : levelData.levels)
        m_CampaignMaps.insert(level.map);
}

std::string superMarioBros::LevelEditorManager::CreateLevelFile(const std::string& levelName) const
{
    return LevelData::CreateLevelFile(levelName, m_CurrentMapInfo, FormatLevelInfo());
}

std::string superMarioBros::LevelEditorManager::GetMissingSaveRequirement() const
{
    if (m_CurrentMapInfo.type == MapType::Exit)
    {
        if (m_CurrentMapInfo.arrival.has_value() == false)
            return "Place the exit area arrival before saving";

        return {};
    }

    if (m_CurrentMapInfo.type == MapType::Bonus)
    {
        if (m_CurrentMapInfo.arrival.has_value() == false)
            return "Place the bonus area arrival before saving";

        if (m_CurrentMapInfo.exit.has_value() == false && m_CurrentMapInfo.dropZoneMarker.has_value() == false)
            return "Place the bonus area exit or the drop zone marker before saving";

        if (m_PendingWarp.has_value())
            return "Finish the warp (choose its target) before saving";

        return {};
    }

    if (m_CurrentMapInfo.start.has_value() == false)
        return "Place the start position before saving";

    if (m_PendingWarp.has_value())
        return "Finish the warp (place its return point) before saving";

    if (m_PendingMazeLoop.has_value())
        return "Finish the repeat zone path (place its end) before saving";

    if (m_PendingCastleWallColumn.has_value())
        return "Finish the castle wall (click its last column) before saving";

    return {};
}

void superMarioBros::LevelEditorManager::SetStartCell(const sf::Vector2i& cell)
{
    m_CurrentMapInfo.start = cell;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetBonusAreaArrival(const WarpArrival& arrival)
{
    m_CurrentMapInfo.arrival = arrival;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetBonusAreaExit(const WarpEntrance& exit)
{
    m_CurrentMapInfo.exit = exit;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetDropZoneMarker(const sf::Vector2i& cell)
{
    m_CurrentMapInfo.dropZoneMarker = cell;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::BeginWarp(const WarpEntrance& entrance)
{
    m_PendingWarp = WarpInfo{ .entrance = entrance };  // NOLINT(clang-diagnostic-missing-designated-field-initializers) information is purposely split
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetPendingWarpTarget(const std::string& targetMap)
{
    if (m_PendingWarp.has_value() == false)
        return;

    m_PendingWarp->targetMap = targetMap;
    OnWarpTargetChosenEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteWarp(const WarpArrival& returnPoint)
{
    if (IsWaitingForWarpReturn() == false)
        return;

    if (m_PendingWarp.has_value() == false)
        throw std::runtime_error("No pending warp to complete.");
    
    m_PendingWarp->returnPoint = returnPoint;
    m_CurrentMapInfo.warps.push_back(m_PendingWarp.value());
    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteOneWayWarp(const std::string& targetMap)
{
    if (IsWaitingForWarpTarget() == false || m_PendingWarp.has_value() == false)
        return;

    m_PendingWarp->targetMap = targetMap;
    m_CurrentMapInfo.warps.push_back(m_PendingWarp.value());
    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteLevelWarp(const std::string& targetLevel)
{
    if (IsWaitingForWarpTarget() == false || m_PendingWarp.has_value() == false)
        return;

    m_PendingWarp->targetLevel = targetLevel;
    m_CurrentMapInfo.warps.push_back(m_PendingWarp.value());
    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteBonusAreaExit()
{
    if (IsWaitingForWarpTarget() == false || m_PendingWarp.has_value() == false)
        return;

    m_CurrentMapInfo.exit = m_PendingWarp->entrance;
    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CancelPendingWarp()
{
    if (m_PendingWarp.has_value() == false)
        return;

    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetPendingMazeLoop(const MazeLoopInfo& mazeLoopInfo)
{
    m_PendingMazeLoop = mazeLoopInfo;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteMazeLoop()
{
    if (m_PendingMazeLoop.has_value() == false)
        return;

    const auto it = std::ranges::upper_bound(m_CurrentMapInfo.mazeLoops, m_PendingMazeLoop->triggerColumn, {}, &MazeLoopInfo::triggerColumn);
    m_CurrentMapInfo.mazeLoops.insert(it, m_PendingMazeLoop.value());
    m_PendingMazeLoop.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CancelPendingMazeLoop()
{
    if (m_PendingMazeLoop.has_value() == false)
        return;

    m_PendingMazeLoop.reset();
    OnMapInfoChangedEvent.Broadcast();
}

bool superMarioBros::LevelEditorManager::IsMazeLoopLabelCell(const MazeLoopInfo& mazeLoopInfo, const sf::Vector2i& cell)
{
    const EditorData& editorData = GameData::GetInstance().GetEditorData();
    if (cell.y == editorData.repeatZoneLabelRow && (cell.x == mazeLoopInfo.repeatColumn || cell.x == mazeLoopInfo.triggerColumn))
        return true;

    return mazeLoopInfo.path.empty() == false && cell == sf::Vector2i{ mazeLoopInfo.path.front().column, mazeLoopInfo.path.front().firstRow - editorData.repeatZoneTextRowsAbove };
}

bool superMarioBros::LevelEditorManager::IsMazeLoopPathCell(const MazeLoopInfo& mazeLoopInfo, const sf::Vector2i& cell)
{
    const MazeLoopPathColumn* pathColumn = mazeLoopInfo.FindPathColumn(cell.x);
    return pathColumn != nullptr && cell.y >= pathColumn->firstRow && cell.y <= pathColumn->lastRow;
}

bool superMarioBros::LevelEditorManager::IsCastleWallColumn(const int column) const
{
    return std::ranges::any_of(m_CurrentMapInfo.castleWalls, [column](const CastleWallInfo& castleWall)
    {
        return column >= castleWall.firstColumn && column <= castleWall.lastColumn;
    });
}

void superMarioBros::LevelEditorManager::BeginCastleWall(const int column)
{
    m_PendingCastleWallColumn = column;
    OnMapInfoChangedEvent.Broadcast();
}

std::string superMarioBros::LevelEditorManager::TryCompleteCastleWall(const int column)
{
    if (m_PendingCastleWallColumn.has_value() == false)
        return "Click the first column of the castle wall first";

    const CastleWallInfo newCastleWall{ .firstColumn = std::min(m_PendingCastleWallColumn.value(), column), .lastColumn = std::max(m_PendingCastleWallColumn.value(), column) };
    const bool isOverlapping = std::ranges::any_of(m_CurrentMapInfo.castleWalls, [&newCastleWall](const CastleWallInfo& castleWall)
    {
        return newCastleWall.firstColumn <= castleWall.lastColumn && castleWall.firstColumn <= newCastleWall.lastColumn;
    });

    if (isOverlapping)
        return std::format("A castle wall from column {} to {} would overlap another castle wall", newCastleWall.firstColumn, newCastleWall.lastColumn);

    const auto it = std::ranges::upper_bound(m_CurrentMapInfo.castleWalls, newCastleWall.firstColumn, {}, &CastleWallInfo::firstColumn);
    m_CurrentMapInfo.castleWalls.insert(it, newCastleWall);
    m_PendingCastleWallColumn.reset();
    SyncBackgroundLayers();
    OnMapInfoChangedEvent.Broadcast();
    return {};
}

void superMarioBros::LevelEditorManager::CancelPendingCastleWall()
{
    if (m_PendingCastleWallColumn.has_value() == false)
        return;

    m_PendingCastleWallColumn.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SyncBackgroundLayers() const
{
    GameManager::GetInstance().SetCastleWalls(m_CurrentMapInfo.castleWalls);
    GameManager::GetInstance().SetBackgroundCovers(m_CurrentMapInfo.backgroundCovers);
}

void superMarioBros::LevelEditorManager::ToggleCoverMode()
{
    m_CoverMode = m_CoverMode == CoverMode::Everything ? CoverMode::BackgroundOnly : CoverMode::Everything;
    OnCoverModeChangedEvent.Broadcast();
}

superMarioBros::TileId superMarioBros::LevelEditorManager::GetBackgroundCoverAt(const sf::Vector2i& cell) const
{
    const auto it = std::ranges::find(m_CurrentMapInfo.backgroundCovers, cell, &BackgroundCoverInfo::cell);
    return it != m_CurrentMapInfo.backgroundCovers.end() ? it->tile : tileIds::EMPTY;
}

void superMarioBros::LevelEditorManager::SetBackgroundCover(const sf::Vector2i& cell, const TileId tile)
{
    const auto it = std::ranges::find(m_CurrentMapInfo.backgroundCovers, cell, &BackgroundCoverInfo::cell);
    if (it != m_CurrentMapInfo.backgroundCovers.end())
        it->tile = tile;
    else
        m_CurrentMapInfo.backgroundCovers.push_back(BackgroundCoverInfo{ .cell = cell, .tile = tile });

    SyncBackgroundLayers();
}

bool superMarioBros::LevelEditorManager::RemoveBackgroundCover(const sf::Vector2i& cell)
{
    if (std::erase_if(m_CurrentMapInfo.backgroundCovers, [&cell](const BackgroundCoverInfo& backgroundCover) { return backgroundCover.cell == cell; }) == 0)
        return false;

    SyncBackgroundLayers();
    return true;
}

void superMarioBros::LevelEditorManager::SetBackground(const std::string& background)
{
    m_CurrentMapInfo.background = background;
    GameManager::ApplyBackground(background);
}

void superMarioBros::LevelEditorManager::SetMusic(const std::string& music)
{
    m_CurrentMapInfo.music = music;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetCameraLocked(const bool isLocked)
{
    m_CurrentMapInfo.lockCamera = isLocked;
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetHardMode(const bool isHardMode)
{
    m_CurrentMapInfo.hardMode = isHardMode;
    OnMapInfoChangedEvent.Broadcast();
    ReloadWorld();
}

void superMarioBros::LevelEditorManager::SetTheme(const AreaTheme theme)
{
    if (m_CurrentMapInfo.theme == theme)
        return;

    m_CurrentMapInfo.theme = theme;
    ApplyEditorTheme(theme);
    ReloadWorld();
}

void superMarioBros::LevelEditorManager::ApplyEditorTheme(const AreaTheme theme)
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    GameManager::ApplyTileTheme("B_Background", theme);

    if (const diji::GameObject* blockChoices = sceneManager.GetGameObject("Z_UI_ItemsChoice"))
        blockChoices->GetComponent<diji::TextureComp>()->SetTexture(WorldBuilder::GetThemedTexture("graphics/tiles_sheet_selection.png", theme));

    if (const diji::GameObject* enemyChoices = sceneManager.GetGameObject("UI_EnemiesChoice"))
        enemyChoices->GetComponent<diji::TextureComp>()->SetTexture(WorldBuilder::GetThemedTexture("graphics/enemies_sheet_selection.png", theme));

    if (const diji::GameObject* selector = sceneManager.GetGameObject("X_SelectorPlayer"))
        selector->GetComponent<Selector>()->ApplyTheme(theme);
}

const superMarioBros::PlatformInfo* superMarioBros::LevelEditorManager::FindPlatformInfo(const sf::Vector2i& cell) const
{
    const auto it = std::ranges::find(m_CurrentMapInfo.platforms, cell, &PlatformInfo::cell);
    return it != m_CurrentMapInfo.platforms.end() ? &*it : nullptr;
}

void superMarioBros::LevelEditorManager::SetPlatformInfo(const PlatformInfo& platformInfo)
{
    const auto it = std::ranges::find(m_CurrentMapInfo.platforms, platformInfo.cell, &PlatformInfo::cell);
    if (it != m_CurrentMapInfo.platforms.end())
        *it = platformInfo;
    else
        m_CurrentMapInfo.platforms.push_back(platformInfo);

    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::ReplaceRowPlatforms(const int row, const std::vector<PlatformInfo>& platforms)
{
    std::erase_if(m_CurrentMapInfo.platforms, [row](const PlatformInfo& platform)
    {
        return platform.cell.y == row;
    });
    m_CurrentMapInfo.platforms.insert(m_CurrentMapInfo.platforms.end(), platforms.begin(), platforms.end());

    OnMapInfoChangedEvent.Broadcast();
}

const superMarioBros::FireBarInfo* superMarioBros::LevelEditorManager::FindFireBarInfo(const sf::Vector2i& cell) const
{
    const auto it = std::ranges::find(m_CurrentMapInfo.fireBars, cell, &FireBarInfo::cell);
    return it != m_CurrentMapInfo.fireBars.end() ? &*it : nullptr;
}

bool superMarioBros::LevelEditorManager::IsHardEnemy(const sf::Vector2i& cell) const
{
    return std::ranges::find(m_CurrentMapInfo.hardEnemies, cell) != m_CurrentMapInfo.hardEnemies.end();
}

void superMarioBros::LevelEditorManager::SetHardEnemy(const sf::Vector2i& cell, const bool isHard)
{
    if (IsHardEnemy(cell) == isHard)
        return;

    if (isHard)
        m_CurrentMapInfo.hardEnemies.push_back(cell);
    else
        std::erase(m_CurrentMapInfo.hardEnemies, cell);

    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::SetFireBarInfo(const FireBarInfo& fireBarInfo)
{
    const auto it = std::ranges::find(m_CurrentMapInfo.fireBars, fireBarInfo.cell, &FireBarInfo::cell);
    if (it != m_CurrentMapInfo.fireBars.end())
        *it = fireBarInfo;
    else
        m_CurrentMapInfo.fireBars.push_back(fireBarInfo);

    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::RemoveFireBarInfo(const sf::Vector2i& cell)
{
    if (std::erase_if(m_CurrentMapInfo.fireBars, [&cell](const FireBarInfo& fireBar) { return fireBar.cell == cell; }) == 0)
        return;

    OnMapInfoChangedEvent.Broadcast();
}

std::string superMarioBros::LevelEditorManager::GetMissingPlayRequirement() const
{
    if (m_CurrentMapInfo.start.has_value() == false)
        return "Place the start position before playing";

    if (m_CurrentMapInfo.mazeLoops.empty() == false && LevelData::HasReturningWarp(m_CurrentMapInfo))
        return "Repeat zones can't be combined with warps that return (bonus areas or vines) yet";

    const LevelDataFile levelData = LevelData::Load();
    for (const WarpInfo& warp : m_CurrentMapInfo.warps)
    {
        if (warp.targetLevel.empty() == false)
            continue;

        const auto it = levelData.maps.find(warp.targetMap);
        if (it == levelData.maps.end() || it->second.arrival.has_value() == false)
            return warp.targetMap + " needs an arrival";

        if (it->second.type == MapType::Bonus && it->second.exit.has_value() == false && it->second.dropZoneMarker.has_value() == false)
            return warp.targetMap + " needs an exit or a drop zone marker";
    }

    return {};
}

void superMarioBros::LevelEditorManager::StartPlayTest()
{
    if (m_IsPlayTesting || GetMissingPlayRequirement().empty() == false || m_CurrentMapInfo.start.has_value() == false)
        return;

    m_IsPlayTesting = true;
    GameManager::GetInstance().PrepareLevelTest(m_CurrentMapInfo.start.value());
    OnPlayTestToggledEvent.Broadcast(true);
    ReloadWorld();
}

void superMarioBros::LevelEditorManager::StopPlayTest()
{
    if (m_IsPlayTesting == false) return;

    if (const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayTestExitPosition = player->GetRootComponent()->GetWorldPosition();

    m_IsPlayTesting = false;
    diji::ServiceLocator::GetSoundSystem().StopMusic();
    OnPlayTestToggledEvent.Broadcast(false);
    ReloadWorld();
}

void superMarioBros::LevelEditorManager::RestartPlayTest()
{
    if (m_IsPlayTesting == false) return;

    ReloadWorld();
}

void superMarioBros::LevelEditorManager::ReloadWorld()
{
    if (m_IsReloadingWorld) return;

    m_IsReloadingWorld = true;
    diji::TimerManager::GetInstance().DelayUntilNextTick([this]
    {
        diji::InputManager::GetInstance().ResetCommands();
        diji::SceneManager::GetInstance().GetPhysicsWorld()->DisablePhysics();

        if (const auto player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
            player->Destroy();

        GameManager::GetInstance().OnBonusAreaTriggeredEvent.ClearAllListeners();
        GameManager::GetInstance().DestroyWorld();
        SyncBackgroundLayers();

        diji::TimerManager::GetInstance().DelayUntilNextTick([this]
        {
            m_IsReloadingWorld = false;
            SpawnPlayer();
        });
    });
}

void superMarioBros::LevelEditorManager::SpawnPlayer() const
{
    const auto& sceneManager = diji::SceneManager::GetInstance();

    auto* cameraComp = sceneManager.GetMainCamera()->GetComponent<diji::Camera>();
    cameraComp->SetLevelBoundaries(GameData::GetInstance().GetWorldData().arenaBounds);

    auto playerUPtr = std::make_unique<diji::GameObject>();
    SceneLoader::AddPlayerComponents(playerUPtr.get());
    diji::GameObject* player = sceneManager.SpawnGameObject("X_PlayerChar", std::move(playerUPtr), sf::Vector2f{ 200.0f, 0.0f });

    if (m_IsPlayTesting && m_CurrentMapInfo.mazeLoops.empty() == false)
    {
        GameManager::GetInstance().BuildLevelSegments(m_LevelInfo, m_CurrentMapInfo);
        GameManager::GetInstance().OnNewLevelLoadedEvent.Broadcast();
    }
    else
    {
        GameManager::GetInstance().BuildEditorWorld(m_LevelInfo);
    }

    if (m_IsPlayTesting == false)
    {
        player->SetActive(false);

        const diji::GameObject* selector = sceneManager.GetGameObject("X_SelectorPlayer");
        cameraComp->SetFollow(selector);
        SceneLoader::BindLevelEditorCommands();
        return;
    }

    GameManager::GetInstance().LoadPlayTestWarps(m_CurrentMapInfo);
    GameManager::ApplyLevelCameraBounds(GameManager::GetCameraLockColumns(m_LevelInfo, m_LevelWidth));

    auto* playerCharacterComp = player->GetComponent<PlayerCharacter>();
    playerCharacterComp->LinkLevelObjects();
    playerCharacterComp->OnCastleReachedEvent.AddListener([]
    {
        GetInstance().StopPlayTest();
    });

    sceneManager.GetPhysicsWorld()->EnablePhysics();
    sceneManager.GetPhysicsWorld()->SetGravity(GameData::GetInstance().GetWorldData().gravity);
    SceneLoader::BindPlayerCommands(player);
    SceneLoader::BindPlayTestCommands();
}

bool superMarioBros::LevelEditorManager::TryRemoveMarkerAt(const sf::Vector2i& cell)
{
    bool isRemoved = false;

    if (m_CurrentMapInfo.start.has_value() && m_CurrentMapInfo.start.value() == cell)
    {
        m_CurrentMapInfo.start.reset();
        isRemoved = true;
    }

    if (m_CurrentMapInfo.arrival.has_value() && m_CurrentMapInfo.arrival->cell == cell)
    {
        m_CurrentMapInfo.arrival.reset();
        isRemoved = true;
    }

    if (m_CurrentMapInfo.dropZoneMarker.has_value() && m_CurrentMapInfo.dropZoneMarker.value() == cell)
    {
        m_CurrentMapInfo.dropZoneMarker.reset();
        isRemoved = true;
    }

    if (m_CurrentMapInfo.exit.has_value() && m_CurrentMapInfo.exit->cell == cell)
    {
        m_CurrentMapInfo.exit.reset();
        isRemoved = true;
    }

    if (m_PendingWarp.has_value() && m_PendingWarp->entrance.cell == cell)
    {
        m_PendingWarp.reset();
        isRemoved = true;
    }

    if (m_PendingMazeLoop.has_value() && IsMazeLoopLabelCell(m_PendingMazeLoop.value(), cell))
    {
        m_PendingMazeLoop.reset();
        isRemoved = true;
    }

    if (std::erase_if(m_CurrentMapInfo.mazeLoops, [&cell](const MazeLoopInfo& mazeLoop) { return IsMazeLoopLabelCell(mazeLoop, cell); }) > 0)
        isRemoved = true;

    if (m_PendingCastleWallColumn.has_value() && cell == sf::Vector2i{ m_PendingCastleWallColumn.value(), GameData::GetInstance().GetWorldData().castleWallTopRow })
    {
        m_PendingCastleWallColumn.reset();
        isRemoved = true;
    }

    const auto removedWarpCount = std::erase_if(m_CurrentMapInfo.warps, [&cell](const WarpInfo& warp)
    {
        return warp.entrance.cell == cell || (warp.returnPoint.has_value() && warp.returnPoint->cell == cell);
    });

    if (isRemoved == false && removedWarpCount == 0)
        return false;

    OnMapInfoChangedEvent.Broadcast();
    return true;
}

bool superMarioBros::LevelEditorManager::TryRemoveAreaMarkerAt(const sf::Vector2i& cell)
{
    bool isRemoved = false;

    if (m_PendingMazeLoop.has_value() && IsMazeLoopPathCell(m_PendingMazeLoop.value(), cell))
    {
        m_PendingMazeLoop.reset();
        isRemoved = true;
    }

    if (std::erase_if(m_CurrentMapInfo.mazeLoops, [&cell](const MazeLoopInfo& mazeLoop) { return IsMazeLoopPathCell(mazeLoop, cell); }) > 0)
        isRemoved = true;

    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    const bool isCastleWallRow = cell.y >= worldData.castleWallTopRow && cell.y <= worldData.castleWallBottomRow;
    if (isCastleWallRow && std::erase_if(m_CurrentMapInfo.castleWalls, [&cell](const CastleWallInfo& castleWall) { return cell.x >= castleWall.firstColumn && cell.x <= castleWall.lastColumn; }) > 0)
    {
        SyncBackgroundLayers();
        isRemoved = true;
    }

    if (isRemoved == false)
        return false;

    OnMapInfoChangedEvent.Broadcast();
    return true;
}

std::string superMarioBros::LevelEditorManager::CreateBonusMap()
{
    std::string mapName;
    for (char letter = 'A'; letter <= 'Z'; ++letter)
    {
        std::string candidate = std::string{ "BonusArea" } + letter;
        if (m_LevelNameToFileUMap.contains(candidate) == false)
        {
            mapName = std::move(candidate);
            break;
        }
    }

    if (mapName.empty())
        throw std::runtime_error("No free bonus area name left.");

    CreateMap(mapName, MapInfo{ .file = mapName + ".txt", .type = MapType::Bonus, .background = "black" });  // NOLINT(clang-diagnostic-missing-designated-field-initializers) information is purposely split
    return mapName;
}

std::string superMarioBros::LevelEditorManager::GetExitMap()
{
    const std::string& mapName = GameData::GetInstance().GetEditorData().exitAreaMap;
    if (m_LevelNameToFileUMap.contains(mapName) == false)
        CreateMap(mapName, MapInfo{ .file = mapName + ".txt", .type = MapType::Exit, .background = "background.png" });  // NOLINT(clang-diagnostic-missing-designated-field-initializers) information is purposely split

    return mapName;
}

void superMarioBros::LevelEditorManager::CreateMap(const std::string& mapName, const MapInfo& mapInfo)
{
    LevelData::SaveMapInfo(mapName, mapInfo);

    const std::ofstream file(LevelData::GetMapSavePath(mapInfo.file));
    if (file.is_open() == false)
        throw std::runtime_error("Could not create level file: " + mapInfo.file);

    m_LevelNameToFileUMap[mapName] = mapInfo.file;
    m_MapTypes[mapName] = mapInfo.type;
    LevelData::FlushSavedFiles();
}

int superMarioBros::LevelEditorManager::SetTileAtPosition(const int x, const int y, const TileId value)
{
    if (x < 0)
        return -1;

    if (y < 0 || y >= GameData::GetInstance().GetWorldData().maxLevelHeight)
        return -1;

    if (x >= m_LevelWidth)
    {
        const int newWidth = x + 1;

        std::vector newLevel(static_cast<size_t>(newWidth) * GameData::GetInstance().GetWorldData().maxLevelHeight, tileIds::EMPTY);
        for (int row = 0; row < GameData::GetInstance().GetWorldData().maxLevelHeight; ++row)
        {
            for (int col = 0; col < m_LevelWidth; ++col)
            {
                newLevel[row * newWidth + col] = m_LevelInfo[row * m_LevelWidth + col];
            }
        }

        m_LevelInfo = std::move(newLevel);
        m_LevelWidth = newWidth;
    }

    const TileId previousValue = m_LevelInfo[y * m_LevelWidth + x];
    m_LevelInfo[y * m_LevelWidth + x] = value;

    if (value != previousValue)
        SetHardEnemy(sf::Vector2i{ x, y }, false);

    const bool wasVineBlock = previousValue == tileIds::BRICK_VINE || previousValue == tileIds::LUCKY_BLOCK_VINE;
    if (wasVineBlock && value != previousValue)
    {
        const sf::Vector2i cell{ x, y };
        if (m_PendingWarp.has_value() && m_PendingWarp->entrance.cell == cell)
            m_PendingWarp.reset();

        if (std::erase_if(m_CurrentMapInfo.warps, [&cell](const WarpInfo& warp) { return warp.entrance.cell == cell; }) > 0)
            OnMapInfoChangedEvent.Broadcast();
    }

    if (value == tileIds::EMPTY && x == m_LevelWidth - 1)
        TrimEmptyEndColumns();

    return m_LevelWidth;
}

void superMarioBros::LevelEditorManager::TrimEmptyEndColumns()
{
    const int rows = GameData::GetInstance().GetWorldData().maxLevelHeight;

    int newWidth = m_LevelWidth;
    while (newWidth > 1)
    {
        bool isColumnEmpty = true;
        for (int row = 0; row < rows; ++row)
        {
            if (m_LevelInfo[row * m_LevelWidth + newWidth - 1] != tileIds::EMPTY)
            {
                isColumnEmpty = false;
                break;
            }
        }

        if (isColumnEmpty == false)
            break;

        --newWidth;
    }

    if (newWidth == m_LevelWidth)
        return;

    std::vector newLevel(static_cast<size_t>(newWidth) * rows, tileIds::EMPTY);
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < newWidth; ++col)
        {
            newLevel[row * newWidth + col] = m_LevelInfo[row * m_LevelWidth + col];
        }
    }

    m_LevelInfo = std::move(newLevel);
    m_LevelWidth = newWidth;
}

superMarioBros::TileId superMarioBros::LevelEditorManager::GetLevelInfoAtPos(const int x, const int y) const
{
    if (x < 0 || y < 0 || y >= GameData::GetInstance().GetWorldData().maxLevelHeight)
        return tileIds::EMPTY;

    const int cols = static_cast<int>(m_LevelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;

    if (x >= cols)
        return tileIds::EMPTY;

    return m_LevelInfo[y * cols + x];
}

void superMarioBros::LevelEditorManager::SaveLevelInfo(const std::string& filepath) const
{
    const std::string levelText = FormatLevelInfo();

    std::ofstream file(filepath);

    if (file.is_open() == false)
        throw std::runtime_error("Could not save level file: " + filepath);

    file << levelText;
    file.close();
}

std::string superMarioBros::LevelEditorManager::FormatLevelInfo() const
{
    if (m_LevelInfo.size() % static_cast<size_t>(GameData::GetInstance().GetWorldData().maxLevelHeight) != 0)
        throw std::runtime_error("Level data is not divisible by 13.");

    const int rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    const int cols = static_cast<int>(m_LevelInfo.size()) / rows;

    std::string levelText;
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            if (col > 0)
                levelText += ' ';

            const int index = row * cols + col;
            levelText += std::format("{:03}", m_LevelInfo[index]);
        }

        levelText += '\n';
    }

    return levelText;
}

void superMarioBros::LevelEditorManager::RecalculateLevelWidth()
{
    m_LevelWidth = static_cast<int>(m_LevelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
}
