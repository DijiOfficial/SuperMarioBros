#pragma once
#include "Engine/Collision/Collider.h"
#include "Engine/Interfaces/EventSystem.h"
#include "Engine/Singleton/Singleton.h"
#include "../Helpers/LevelData.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    enum class Directions;
}

namespace superMarioBros
{
    enum class PlayerHealthState : std::uint8_t
    {
        Small = 0,
        Big = 1,
        Fire = 2
    };

    struct AreaArrival
    {
        sf::Vector2f position;
        WarpExitType exitType = WarpExitType::Drop;
        bool isClimbingVine = false;
    };

    class GameManager final : public diji::Singleton<GameManager>
    {
    public:
        [[nodiscard]] PlayerHealthState GetCurrentPlayerState() const { return m_CurrentPlayerState; }
        [[nodiscard]] PlayerHealthState GetLastPlayerState() const { return m_LastPlayerState; }

        diji::Event<> OnPlayerSwitchedEvent;
        diji::Event<> OnNewLevelLoadedEvent;
        diji::Event<int> OnScoreAddedEvent;
        diji::Event<> OnCoinCollectedEvent;
        diji::Event<> OnLevelClearedEvent;
        diji::Event<diji::Directions> OnBonusAreaTriggeredEvent;

        void LoadLevel();
        void LoadLevel(const std::string& levelFilePath);
        void DestroyWorld();
        void BuildEditorWorld(const std::vector<TileId>& levelInfo);
        void LoadPlayTestWarps(const MapInfo& mapInfo);
        void PrepareLevelTest(const sf::Vector2i& startCell);
        void EmptyLevel();
        void ClearLevelInfo() { m_LevelInfo = std::vector<TileId>(); }
        void SwitchToNextScene();
        [[nodiscard]] const std::vector<TileId>& GetLevelInfo() const { return m_LevelInfo; }
        [[nodiscard]] const sf::Vector2u& GetStartPosition() const { return m_StartPosition; }
        [[nodiscard]] std::string GetCurrentLevelName();
        [[nodiscard]] int GetRows() const { return m_Rows; }
        [[nodiscard]] int GetCols() const { return m_Cols; }
        [[nodiscard]] int GetSourceColumn(int layoutColumn) const;
        void SetLevelCleared();
        void ResetLevel(bool playerDied = true);
        void SwitchCurrentPlayerState();
        void SetPlayerState(const PlayerHealthState newState) { m_CurrentPlayerState = newState; }
        void FireballAdded() { ++m_TotalFireballsInLevel; }
        void FireballRemoved() { --m_TotalFireballsInLevel; }
        [[nodiscard]] bool CanSpawnFireball() const { return m_TotalFireballsInLevel < 2; }

        static void SpawnPointsText(const sf::Vector2f& position, const std::string& score);
        static void ApplyBackground(const std::string& background);

        struct PlayerInfo
        {
            int totalLives = 3;
            int totalCoins = 0;
            int totalScore = 0;
            int currentLevel = 1;
            bool checkPointActivated = false;
            sf::Vector2f checkPointPosition = { 0.0f, 0.0f };
        };
        [[nodiscard]] const PlayerInfo& GetPlayerInfo() const { return m_PlayerInfo; }
        void LoseLife() { --m_PlayerInfo.totalLives; }
        void AddLife();
        void TriggerCheckPoint(const sf::Vector2f& pos) { m_PlayerInfo.checkPointActivated = true; m_PlayerInfo.checkPointPosition = pos; }
        void SaveScore(const int score) { m_PlayerInfo.totalScore = score; }
        void SaveCoins(const int coins) { m_PlayerInfo.totalCoins = coins; }
        void ResetPlayerInfo();
        void ReturnToMainMenu();
        [[nodiscard]] std::unordered_set<diji::Collider*> GetEnemyColliders() const { return m_EnemyColliders; }
        [[nodiscard]] bool IsCheckPointActivated() const { return m_PlayerInfo.checkPointActivated; }
        [[nodiscard]] const sf::Vector2f& GetCheckPointPosition() const { return m_PlayerInfo.checkPointPosition; }

        [[nodiscard]] int GetHighScoreFromFile() const;
        void SaveHighScoreToFile() const;
        void AddEnemyCollider(diji::Collider* collider) { m_EnemyColliders.insert(collider); }
        void RemoveEnemyCollider(diji::Collider* collider) { m_EnemyColliders.erase(collider); }
        void SetActiveFrenzy(const EnemyFrenzy frenzy) { m_ActiveFrenzy = frenzy; }
        [[nodiscard]] EnemyFrenzy GetActiveFrenzy() const { return m_ActiveFrenzy; }
        void CreateEmptyWorld();
        [[nodiscard]] std::vector<const diji::GameObject*> PlaceNewItem(int x, int y, TileId itemID) const;
        [[nodiscard]] const diji::GameObject* PlaceFireBar(const FireBarInfo& fireBarInfo) const;
        [[nodiscard]] const diji::GameObject* PlaceNewPlatform(int x, int y, int width, const PlatformInfo* platformInfo, TileId tileId) const;
        void AttachToWorldObject(const diji::GameObject* object) const;
        void BuildLevelSegments(const std::vector<TileId>& levelInfo, const MapInfo& mapInfo);
        void RepeatMazeLoop(int layoutColumn, const MazeLoopInfo& mazeLoopInfo);

        static void ApplyTileTheme(const std::string& tileLayerName, AreaTheme theme);
        static void ApplyLevelCameraBounds(int cols);
        [[nodiscard]] static std::string GetAreaMusic(const MapInfo& mapInfo);
        [[nodiscard]] static int GetCameraLockColumns(const std::vector<TileId>& levelInfo, int cols);
        void TriggerWarp(diji::Directions direction, const std::string& targetMap, const std::string& targetLevel);
        [[nodiscard]] bool HasPendingLevelWarp() const { return m_PendingWarpLevel.empty() == false; }
        void WarpToLevel();
        void HideCurrentArea() const;
        void PlayAreaMusic() const;
        [[nodiscard]] AreaArrival ShowNextArea();
        [[nodiscard]] bool IsInBonusArea() const { return m_IsInBonusArea; }
        [[nodiscard]] bool IsInVineArea() const { return m_IsInBonusArea && m_IsVineWarp; }
        [[nodiscard]] bool IsInDropZone() const { return m_IsInBonusArea && m_IsBonusAreaDropZone; }
        [[nodiscard]] AreaTheme GetCurrentTheme() const { return m_IsInBonusArea ? m_BonusAreaTheme : m_LevelTheme; }
        [[nodiscard]] bool IsInWater() const { return (m_IsInBonusArea ? m_BonusAreaTheme : m_LevelTheme) == AreaTheme::Water; }
        [[nodiscard]] diji::GameObject* GetWorldGameObject() const { return m_WorldGameObject; }
        [[nodiscard]] diji::GameObject* GetBonusAreaWorldGameObject() const { return m_BonusAreaWorldGameObject; }
        [[nodiscard]] const std::vector<TileId>& GetBonusAreaInfo() const { return m_BonusAreaInfo; }
        [[nodiscard]] int GetBonusAreaRows() const { return m_BonusAreaRows; }
        [[nodiscard]] int GetBonusAreaCols() const { return m_BonusAreaCols; }
        [[nodiscard]] int GetBonusAreaColumnOffset() const { return m_BonusAreaColumnOffset; }
        void SetCastleWalls(const std::vector<CastleWallInfo>& castleWalls) { m_CastleWalls = castleWalls; }
        [[nodiscard]] std::vector<bool> GetCastleWallColumns() const;
        [[nodiscard]] std::vector<bool> GetEditorCastleWallColumns(int cols) const { return BuildCastleWallColumns(m_CastleWalls, cols); }
        [[nodiscard]] std::vector<bool> GetBonusAreaCastleWallColumns() const { return BuildCastleWallColumns(m_BonusAreaCastleWalls, m_BonusAreaCols); }
        [[nodiscard]] static std::vector<bool> BuildCastleWallColumns(const std::vector<CastleWallInfo>& castleWalls, int cols);
        void SetBackgroundCovers(const std::vector<BackgroundCoverInfo>& backgroundCovers) { m_BackgroundCovers = backgroundCovers; }
        [[nodiscard]] std::vector<TileId> GetBackgroundCoverTiles() const;
        [[nodiscard]] std::vector<TileId> GetEditorBackgroundCoverTiles(int rows, int cols) const { return BuildBackgroundCoverTiles(m_BackgroundCovers, rows, cols); }
        [[nodiscard]] std::vector<TileId> GetBonusAreaBackgroundCoverTiles() const { return BuildBackgroundCoverTiles(m_BonusAreaBackgroundCovers, m_BonusAreaRows, m_BonusAreaCols); }
        [[nodiscard]] static std::vector<TileId> BuildBackgroundCoverTiles(const std::vector<BackgroundCoverInfo>& backgroundCovers, int rows, int cols);

    private:
        diji::GameObject* m_WorldGameObject = nullptr;
        std::unordered_set<diji::Collider*> m_EnemyColliders;
        EnemyFrenzy m_ActiveFrenzy = EnemyFrenzy::None;
        std::vector<std::unique_ptr<diji::Collider>> m_TileColliders;
        PlayerHealthState m_CurrentPlayerState = PlayerHealthState::Small;
        PlayerHealthState m_LastPlayerState = PlayerHealthState::Small;
        sf::Vector2u m_StartPosition;
        std::vector<TileId> m_LevelInfo;
		// todo: remove string literal
        const std::string m_HighScoreFileName = "../SuperMarioBros/Resources/levels/highscores.txt";
        int m_Rows = 0;
        int m_Cols = 0;
        int m_TotalFireballsInLevel = 0;
        bool m_ShouldPlayTransition = false;
        bool m_IsLevelAlreadyCleared = false;
        PlayerInfo m_PlayerInfo;

        // Level Data
        std::string m_TransitionMapName;
        std::vector<LevelEntry> m_Levels;
        std::unordered_map<std::string, MapInfo> m_Maps;

        // Bonus Area
        diji::GameObject* m_BonusAreaWorldGameObject = nullptr;
        std::vector<TileId> m_BonusAreaInfo;
        AreaArrival m_BonusAreaArrival;
        AreaArrival m_BonusAreaReturn;
        std::string m_LevelBackground;
        std::string m_BonusAreaBackground;
        std::vector<CastleWallInfo> m_CastleWalls;
        std::vector<CastleWallInfo> m_BonusAreaCastleWalls;
        std::vector<BackgroundCoverInfo> m_BackgroundCovers;
        std::vector<BackgroundCoverInfo> m_BonusAreaBackgroundCovers;
        std::string m_LevelMusic;
        std::string m_BonusAreaMusic;
        AreaTheme m_LevelTheme = AreaTheme::Overworld;
        AreaTheme m_BonusAreaTheme = AreaTheme::Overworld;
        int m_BonusAreaRows = 0;
        int m_BonusAreaCols = 0;
        int m_BonusAreaColumnOffset = 0;
        bool m_IsInBonusArea = false;

        // Maze Loops
        struct LevelRange
        {
            int firstColumn{};
            int endColumn{};
        };
        struct LevelSegment
        {
            int firstColumn{};
            std::vector<diji::GameObject*> objects;
        };
        std::vector<TileId> m_SourceLevelInfo;
        int m_SourceCols = 0;
        MapInfo m_SegmentedMapInfo;
        std::vector<LevelRange> m_LevelLayout;
        std::vector<LevelSegment> m_LevelSegments;

        // Exit Area
        std::string m_PendingExitMap;

        // Warp Zone
        std::string m_PendingWarpLevel;
        std::vector<WarpInfo> m_CurrentWarps;
        bool m_IsVineWarp = false;
        bool m_IsBonusAreaDropZone = false;
        bool m_IsBonusAreaCameraLocked = false;
        sf::FloatRect m_SavedLevelCameraArena;
        float m_SavedLevelCameraProgress = 0.0f;
        int m_SavedLevelMilestone = 0;

        void LoadLevelData();
        [[nodiscard]] const MapInfo& GetMapInfo(const std::string& mapName) const;
        [[nodiscard]] const LevelEntry& GetCurrentLevelEntry() const;
        void ReadLevelInfo(const std::string& filepath);
        void CreateWorld();
        static void ReadLevelFile(const std::string& filepath, std::vector<TileId>& levelInfo, int& rows, int& cols);
        static void RemoveHardEnemies(std::vector<TileId>& levelInfo, int cols, const MapInfo& mapInfo);
        void ResetBonusArea();
        void LoadBonusArea(const WarpInfo& warp);
        void LoadBonusAreaForWarp(const WarpInfo& warp);
        void EnterBonusAreaCamera();
        void RestoreLevelCamera() const;
        static void LinkVineWarp(const diji::GameObject* world, const sf::Vector2i& cell, const std::string& targetMap);
        void LoadWarps(const diji::GameObject* world, const MapInfo& mapInfo);
        [[nodiscard]] std::vector<int> GetMazeLoopTriggerColumns(int sourceColumn) const;
        [[nodiscard]] std::vector<int> GetLayoutColumns(int sourceColumn) const;
        void RebuildLevelFrom(int layoutColumn);
        static void CollectColliders(const diji::GameObject* object, std::vector<diji::Collider*>& colliders);
        void BuildLevelSegment(int firstColumn, int endColumn);
        [[nodiscard]] AreaArrival LoadExitArea(const std::string& mapName);
        void RevealExitArea(bool isCameraLocked) const;
        void UnloadBonusArea();
        void ClearListeners();
        void SavePlayerState();
    };
}
