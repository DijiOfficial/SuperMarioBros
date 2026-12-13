#pragma once
#include "Engine/Interfaces/EventSystem.h"
#include "Engine/Singleton/Singleton.h"
#include "../Helpers/LevelData.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace superMarioBros
{
    enum class CoverMode
    {
        Everything,
        BackgroundOnly
    };

    class LevelEditorManager final : public diji::Singleton<LevelEditorManager>
    {
    public:
        void Init();
        void LoadLevel(const std::string& levelName);
        void LoadNewLevel();
        void SaveNewMap(const std::string& levelName, const std::string& levelPath);
        void SaveMap() ;
        [[nodiscard]] std::vector<std::string> GetLevelNames() const;
        [[nodiscard]] std::vector<std::string> GetMapNames(MapType type) const;
        [[nodiscard]] static std::vector<std::string> GetLevelOrderNames();
        [[nodiscard]] std::vector<std::string> GetCustomLevelNames() const;
        [[nodiscard]] bool IsCustomLevel(const std::string& mapName) const;
        void ReloadMapList();
        [[nodiscard]] std::string CreateLevelFile(const std::string& levelName) const;
        [[nodiscard]] sf::Vector2f m_SelectorPosition;

        [[nodiscard]] const std::string& GetCurrentLevelName() const { return m_CurrentLevelName; }
        [[nodiscard]] bool DoesLevelExist(const std::string& levelName) const { return m_LevelNameToFileUMap.contains(levelName); }
        void SetLevelInfo(const std::vector<TileId>& levelInfo) { m_LevelInfo = levelInfo; RecalculateLevelWidth(); OnLevelLoadedEvent.Broadcast(); }
        [[nodiscard]] int SetTileAtPosition(int x, int y, TileId value);
        [[nodiscard]] const std::vector<TileId>& GetLevelInfo() const { return m_LevelInfo; }
        [[nodiscard]] TileId GetLevelInfoAtPos(int x, int y) const;
        [[nodiscard]] int GetLevelWidth() const { return m_LevelWidth; }

        [[nodiscard]] const MapInfo& GetCurrentMapInfo() const { return m_CurrentMapInfo; }
        [[nodiscard]] const std::optional<WarpInfo>& GetPendingWarp() const { return m_PendingWarp; }
        [[nodiscard]] bool IsWaitingForWarpTarget() const { return m_PendingWarp.has_value() && m_PendingWarp->targetMap.empty(); }
        [[nodiscard]] bool IsWaitingForWarpReturn() const { return m_PendingWarp.has_value() && m_PendingWarp->targetMap.empty() == false; }
        [[nodiscard]] const std::optional<MazeLoopInfo>& GetPendingMazeLoop() const { return m_PendingMazeLoop; }
        [[nodiscard]] const std::optional<int>& GetPendingCastleWallColumn() const { return m_PendingCastleWallColumn; }
        [[nodiscard]] bool IsCastleWallColumn(int column) const;
        [[nodiscard]] std::string GetMissingSaveRequirement() const;
        void SetStartCell(const sf::Vector2i& cell);
        void SetBonusAreaArrival(const WarpArrival& arrival);
        void SetBonusAreaExit(const WarpEntrance& exit);
        void SetDropZoneMarker(const sf::Vector2i& cell);
        void BeginWarp(const WarpEntrance& entrance);
        void SetPendingWarpTarget(const std::string& targetMap);
        void CompleteWarp(const WarpArrival& returnPoint);
        void CompleteOneWayWarp(const std::string& targetMap);
        void CompleteLevelWarp(const std::string& targetLevel);
        void CompleteBonusAreaExit();
        void CancelPendingWarp();
        void SetPendingMazeLoop(const MazeLoopInfo& mazeLoopInfo);
        void CompleteMazeLoop();
        void CancelPendingMazeLoop();
        void BeginCastleWall(int column);
        [[nodiscard]] std::string TryCompleteCastleWall(int column);
        void CancelPendingCastleWall();
        void SetBackground(const std::string& background);
        void SetTheme(AreaTheme theme);
        void SetMusic(const std::string& music);
        void SetCameraLocked(bool isLocked);
        void SetHardMode(bool isHardMode);
        static void ApplyEditorTheme(AreaTheme theme);
        [[nodiscard]] const PlatformInfo* FindPlatformInfo(const sf::Vector2i& cell) const;
        void SetPlatformInfo(const PlatformInfo& platformInfo);
        void ReplaceRowPlatforms(int row, const std::vector<PlatformInfo>& platforms);
        [[nodiscard]] const FireBarInfo* FindFireBarInfo(const sf::Vector2i& cell) const;
        void SetFireBarInfo(const FireBarInfo& fireBarInfo);
        [[nodiscard]] bool IsHardEnemy(const sf::Vector2i& cell) const;
        void SetHardEnemy(const sf::Vector2i& cell, bool isHard);
        void RemoveFireBarInfo(const sf::Vector2i& cell);
        [[nodiscard]] CoverMode GetCoverMode() const { return m_CoverMode; }
        void ToggleCoverMode();
        [[nodiscard]] TileId GetBackgroundCoverAt(const sf::Vector2i& cell) const;
        void SetBackgroundCover(const sf::Vector2i& cell, TileId tile);
        [[nodiscard]] bool RemoveBackgroundCover(const sf::Vector2i& cell);

        [[nodiscard]] bool IsPlayTesting() const { return m_IsPlayTesting; }
        [[nodiscard]] const sf::Vector2f& GetPlayTestExitPosition() const { return m_PlayTestExitPosition; }
        [[nodiscard]] std::string GetMissingPlayRequirement() const;
        void StartPlayTest();
        void StopPlayTest();
        void RestartPlayTest();
        [[nodiscard]] bool TryRemoveMarkerAt(const sf::Vector2i& cell);
        [[nodiscard]] bool TryRemoveAreaMarkerAt(const sf::Vector2i& cell);
        [[nodiscard]] std::string CreateBonusMap();
        [[nodiscard]] std::string GetExitMap();

        diji::Event<> OnLevelLoadedEvent;
        diji::Event<> OnMapInfoChangedEvent;
        diji::Event<> OnWarpTargetChosenEvent;
        diji::Event<bool> OnPlayTestToggledEvent;
        diji::Event<> OnCoverModeChangedEvent;

    private:
        std::string m_CurrentLevelName = "New Level";
        int m_LevelWidth = -1;
        std::unordered_map<std::string, std::string> m_LevelNameToFileUMap;
        std::unordered_map<std::string, MapType> m_MapTypes;
        std::unordered_set<std::string> m_CampaignMaps;
        std::vector<TileId> m_LevelInfo;
        MapInfo m_CurrentMapInfo;
        std::optional<WarpInfo> m_PendingWarp;
        std::optional<MazeLoopInfo> m_PendingMazeLoop;
        std::optional<int> m_PendingCastleWallColumn;
        sf::Vector2f m_PlayTestExitPosition{ 0.0f, 0.0f };
        CoverMode m_CoverMode = CoverMode::Everything;
        bool m_IsPlayTesting = false;
        bool m_IsReloadingWorld = false;

        void SaveLevelInfo(const std::string& filepath) const;
        [[nodiscard]] std::string FormatLevelInfo() const;
        void ReloadWorld();
        void SpawnPlayer() const;
        void RecalculateLevelWidth();
        void TrimEmptyEndColumns();
        void CreateMap(const std::string& mapName, const MapInfo& mapInfo);
        void SyncBackgroundLayers() const;
        [[nodiscard]] static bool IsMazeLoopLabelCell(const MazeLoopInfo& mazeLoopInfo, const sf::Vector2i& cell);
        [[nodiscard]] static bool IsMazeLoopPathCell(const MazeLoopInfo& mazeLoopInfo, const sf::Vector2i& cell);
    };
}
