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
#include "../Components/Backgrounds/CustomBackgroundRenderer.h"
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
    const LevelDataFile levelData = LevelData::Load();

    m_LevelNameToFileUMap.clear();
    m_MapTypes.clear();

    for (const auto& [mapName, mapInfo] : levelData.maps)
    {
        m_LevelNameToFileUMap[mapName] = mapInfo.file;
        m_MapTypes[mapName] = mapInfo.type;
    }

    GameManager::GetInstance().CreateEmptyWorld();
    WorldBuilder::Init();
}

void superMarioBros::LevelEditorManager::LoadLevel(const std::string& levelName)
{
    GameManager::GetInstance().LoadLevel(m_LevelNameToFileUMap[levelName]);
    m_CurrentLevelName = levelName;

    const LevelDataFile levelData = LevelData::Load();
    const auto it = levelData.maps.find(levelName);
    m_CurrentMapInfo = it != levelData.maps.end() ? it->second : MapInfo{};
    m_PendingWarp.reset();
    m_PendingMazeLoop.reset();
    GameManager::ApplyBackground(m_CurrentMapInfo.background);
    ApplyEditorTheme(m_CurrentMapInfo.theme);
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::LoadNewLevel()
{
    GameManager::GetInstance().EmptyLevel();
    m_LevelInfo = std::vector<TileId>();
    m_CurrentLevelName = "New Level";
    m_LevelWidth = -1;
    m_CurrentMapInfo = MapInfo{};
    m_PendingWarp.reset();
    m_PendingMazeLoop.reset();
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

    LevelData::SaveMapInfo(levelName, m_CurrentMapInfo);

    SaveLevelInfo(MAPS_PATH + levelPath);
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
    for (const auto& [name, map] : LevelData::Load().levels)
        levelNames.push_back(name);

    return levelNames;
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

        return {};
    }

    if (m_CurrentMapInfo.start.has_value() == false)
        return "Place the start position before saving";

    if (m_PendingWarp.has_value())
        return "Finish the warp (place its return point) before saving";

    if (m_PendingMazeLoop.has_value())
        return "Finish the repeat zone (place where it repeats from) before saving";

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
    if (IsWaitingForWarpTarget() == false)
        return;

    m_PendingWarp->targetMap = targetMap;  // NOLINT(bugprone-unchecked-optional-access, bugprone-unchecked-optional-access), it's checked in the method above
    m_CurrentMapInfo.warps.push_back(m_PendingWarp.value());  // NOLINT(bugprone-unchecked-optional-access)
    m_PendingWarp.reset();
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteLevelWarp(const std::string& targetLevel)
{
    if (IsWaitingForWarpTarget() == false)
        return;

    m_PendingWarp->targetLevel = targetLevel;
    m_CurrentMapInfo.warps.push_back(m_PendingWarp.value());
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

void superMarioBros::LevelEditorManager::BeginMazeLoop(const sf::Vector2i& triggerCell)
{
    m_PendingMazeLoop = MazeLoopInfo{ .triggerColumn = triggerCell.x, .firstPassRow = triggerCell.y, .lastPassRow = triggerCell.y, .repeatColumn = triggerCell.x };
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::ExtendPendingMazeLoop(const int row)
{
    if (m_PendingMazeLoop.has_value() == false)
        return;

    m_PendingMazeLoop->firstPassRow = std::min(m_PendingMazeLoop->firstPassRow, row);
    m_PendingMazeLoop->lastPassRow = std::max(m_PendingMazeLoop->lastPassRow, row);
    OnMapInfoChangedEvent.Broadcast();
}

void superMarioBros::LevelEditorManager::CompleteMazeLoop(const int repeatColumn)
{
    if (m_PendingMazeLoop.has_value() == false)
        return;

    m_PendingMazeLoop->repeatColumn = repeatColumn;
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

bool superMarioBros::LevelEditorManager::IsMazeLoopMarkerCell(const MazeLoopInfo& mazeLoopInfo, const sf::Vector2i& cell)
{
    const int labelRow = mazeLoopInfo.firstPassRow - GameData::GetInstance().GetEditorData().repeatZoneTextRowsAbove;
    if (cell.x == mazeLoopInfo.repeatColumn && cell.y == labelRow)
        return true;

    return cell.x == mazeLoopInfo.triggerColumn && cell.y >= labelRow && cell.y <= mazeLoopInfo.lastPassRow;
}

void superMarioBros::LevelEditorManager::SetBackground(const std::string& background)
{
    m_CurrentMapInfo.background = background;
    GameManager::ApplyBackground(background);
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

    if (m_CurrentMapInfo.mazeLoops.empty() == false && m_CurrentMapInfo.warps.empty() == false)
        return "Repeat zones and warps can't be combined yet";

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
    if (m_IsPlayTesting || GetMissingPlayRequirement().empty() == false)
        return;

    m_IsPlayTesting = true;
    GameManager::GetInstance().PrepareLevelTest(m_CurrentMapInfo.start.value());  // NOLINT(bugprone-unchecked-optional-access), again it's checked above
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

    auto* backgroundRendererComp = sceneManager.GetGameObject("A_StaticBackground")->GetComponent<CustomBackgroundRenderer>();

    if (m_IsPlayTesting == false)
    {
        player->SetActive(false);

        const diji::GameObject* selector = sceneManager.GetGameObject("X_SelectorPlayer");
        cameraComp->SetFollow(selector);
        backgroundRendererComp->SetFollowTransform(selector->GetRootComponent());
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

    backgroundRendererComp->SetFollowTransform(player->GetRootComponent());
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

    if (m_PendingMazeLoop.has_value() && IsMazeLoopMarkerCell(m_PendingMazeLoop.value(), cell))
    {
        m_PendingMazeLoop.reset();
        isRemoved = true;
    }

    if (std::erase_if(m_CurrentMapInfo.mazeLoops, [&cell](const MazeLoopInfo& mazeLoop) { return IsMazeLoopMarkerCell(mazeLoop, cell); }) > 0)
        isRemoved = true;

    const auto removedWarpCount = std::erase_if(m_CurrentMapInfo.warps, [&cell](const WarpInfo& warp)
    {
        return warp.entrance.cell == cell || (warp.returnPoint.has_value() && warp.returnPoint->cell == cell);
    });

    if (isRemoved == false && removedWarpCount == 0)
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

    const std::ofstream file(MAPS_PATH + mapInfo.file);
    if (file.is_open() == false)
        throw std::runtime_error("Could not create level file: " + mapInfo.file);

    m_LevelNameToFileUMap[mapName] = mapInfo.file;
    m_MapTypes[mapName] = mapInfo.type;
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

    if (previousValue == tileIds::FIRE_BAR && value != tileIds::FIRE_BAR)
        RemoveFireBarInfo(sf::Vector2i{ x, y });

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
    if (m_LevelInfo.size() % static_cast<size_t>(GameData::GetInstance().GetWorldData().maxLevelHeight) != 0)
        throw std::runtime_error("Level data is not divisible by 13.");

    const int rows = GameData::GetInstance().GetWorldData().maxLevelHeight;
    const int cols = static_cast<int>(m_LevelInfo.size()) / rows;
    
    std::ofstream file(filepath);

    if (file.is_open() == false)
        throw std::runtime_error("Could not save level file: " + filepath);

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            if (col > 0)
                file << ' ';

            const int index = row * cols + col;
            file << std::format("{:03}", m_LevelInfo[index]);
        }

        file << '\n';
    }

    file.close();
}

void superMarioBros::LevelEditorManager::RecalculateLevelWidth()
{
    m_LevelWidth = static_cast<int>(m_LevelInfo.size()) / GameData::GetInstance().GetWorldData().maxLevelHeight;
}
