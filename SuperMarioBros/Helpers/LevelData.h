#pragma once
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    enum class Directions;
}

namespace superMarioBros
{
    static const std::string MAPS_PATH = "../SuperMarioBros/Resources/levels/";
    static const std::string LEVEL_DATA_PATH = MAPS_PATH + "levelData.json";
#ifdef __EMSCRIPTEN__
    static const std::string CUSTOM_MAPS_PATH = "/persist/levels/";
    static const std::string CUSTOM_LEVEL_DATA_PATH = CUSTOM_MAPS_PATH + "customLevelData.json";
    static const std::string UPLOAD_KEYS_PATH = "/persist/uploadKeys.json";
#endif

    using TileId = std::uint16_t;

    namespace tileIds
    {
        inline constexpr TileId NONE = std::numeric_limits<TileId>::max();
        inline constexpr TileId EMPTY = 0;
        inline constexpr TileId PIPE_TOP_LEFT = 20;
        inline constexpr TileId PIPE_TOP_RIGHT = 21;
        inline constexpr TileId PIPE_MIDDLE_LEFT = 22;
        inline constexpr TileId PIPE_MIDDLE_RIGHT = 23;
        inline constexpr TileId SIDE_PIPE_TOP_RIGHT = 24;
        inline constexpr TileId SIDE_PIPE_TOP_LEFT = 27;
        inline constexpr TileId PIRANHA_PLANT = 209;
        inline constexpr TileId CHECK_POINT = 301;
        inline constexpr TileId PLATFORM = 310;
        inline constexpr TileId USED_BLOCK = 130;
        inline constexpr TileId FIRE_BAR_TOOL = 904;
        inline constexpr TileId FIRE_BAR_BLOCK_TOOL = 905;
        inline constexpr TileId HARD_TOOL = 906;
        inline constexpr TileId AXE = 323;
        inline constexpr TileId BRICK_VINE = 105;
        inline constexpr TileId LUCKY_BLOCK_VINE = 115;

        [[nodiscard]] constexpr bool IsFireBarTool(const TileId tileId) { return tileId == FIRE_BAR_TOOL || tileId == FIRE_BAR_BLOCK_TOOL; }
    }

    enum class MapType : std::uint8_t
    {
        Level,
        Bonus,
        Exit
    };

    enum class AreaTheme : std::uint8_t
    {
        Overworld,
        Underground,
        Castle,
        Water,
        Night
    };

    enum class BowserAttack : std::uint8_t
    {
        Fire,
        Hammers,
        Both
    };

    enum class EnemyFrenzy : std::uint8_t
    {
        None,
        SwimmingCheepCheep,
        FlyingCheepCheep,
        BowserFlame,
        Lakitu,
        BulletBill
    };

    enum class WarpExitType : std::uint8_t
    {
        Drop = 0,
        RiseFromPipe = 1
    };

    struct WarpEntrance
    {
        sf::Vector2i cell;
        diji::Directions direction{};
    };

    struct WarpArrival
    {
        sf::Vector2i cell;
        WarpExitType exitType = WarpExitType::Drop;
    };

    struct WarpInfo
    {
        WarpEntrance entrance;
        std::string targetMap;
        std::string targetLevel;
        std::optional<WarpArrival> returnPoint;
    };

    struct PlatformInfo
    {
        sf::Vector2i cell;
        diji::Directions direction{};
        int range{};
    };

    struct BalanceLiftInfo
    {
        sf::Vector2i left;
        sf::Vector2i right;
    };

    struct FireBarInfo
    {
        sf::Vector2i cell;
        bool isClockwise = true;
        bool isFast = false;
        bool isLong = false;

        bool operator==(const FireBarInfo&) const = default;
    };

    struct MazeLoopPathColumn
    {
        int column{};
        int firstRow{};
        int lastRow{};
    };

    struct MazeLoopInfo
    {
        int triggerColumn{};
        int repeatColumn{};
        std::vector<MazeLoopPathColumn> path;

        [[nodiscard]] const MazeLoopPathColumn* FindPathColumn(const int column) const
        {
            if (path.empty() || column < path.front().column || column > path.back().column)
                return nullptr;

            return &path[static_cast<size_t>(column - path.front().column)];
        }
    };

    struct CastleWallInfo
    {
        int firstColumn{};
        int lastColumn{};
    };

    struct BackgroundCoverInfo
    {
        sf::Vector2i cell{};
        TileId tile = tileIds::EMPTY;
    };

    struct MapInfo
    {
        std::string file;
        std::optional<sf::Vector2i> start;
        MapType type = MapType::Level;
        AreaTheme theme = AreaTheme::Overworld;
        std::optional<WarpArrival> arrival;
        std::optional<WarpEntrance> exit;
        std::optional<sf::Vector2i> dropZoneMarker;
        std::vector<WarpInfo> warps;
        std::vector<PlatformInfo> platforms;
        std::vector<BalanceLiftInfo> balanceLifts;
        std::vector<FireBarInfo> fireBars;
        std::vector<MazeLoopInfo> mazeLoops;
        std::vector<CastleWallInfo> castleWalls;
        std::vector<BackgroundCoverInfo> backgroundCovers;
        std::vector<sf::Vector2i> hardEnemies;
        std::string background = "background.png";
        std::string bowserDisguise;
        std::string music;
        bool lockCamera = false;
        bool hardMode = false;
        BowserAttack bowserAttack = BowserAttack::Fire;
    };

    struct LevelEntry
    {
        std::string name;
        std::string map;
        bool hasTransition = false;
    };

    struct LevelDataFile
    {
        std::string transitionMap;
        std::vector<LevelEntry> levels;
        std::unordered_map<std::string, MapInfo> maps;
    };

    class LevelData final
    {
    public:
        [[nodiscard]] static LevelDataFile Load();
        static void SaveMapInfo(const std::string& mapName, const MapInfo& mapInfo);
        [[nodiscard]] static std::string GetMapFilePath(const std::string& file);
        [[nodiscard]] static std::string GetMapSavePath(const std::string& file);
        static void FlushSavedFiles();
        [[nodiscard]] static std::string CreateLevelFile(const std::string& levelName, const MapInfo& mapInfo, const std::string& levelText);
        [[nodiscard]] static std::string ImportLevelFile(const std::string& fileText, std::string& importedLevelName);
#ifdef __EMSCRIPTEN__
        static void SaveUploadKey(const std::string& code, const std::string& deleteKey);
        [[nodiscard]] static std::optional<std::string> GetUploadKey(const std::string& code);
        static void RemoveUploadKey(const std::string& code);
#endif
        [[nodiscard]] static AreaTheme StringToAreaTheme(const std::string& theme);
        [[nodiscard]] static std::string AreaThemeToString(AreaTheme theme);
        [[nodiscard]] static BowserAttack StringToBowserAttack(const std::string& attack);
        [[nodiscard]] static std::string BowserAttackToString(BowserAttack attack);
        [[nodiscard]] static bool HasReturningWarp(const MapInfo& mapInfo);
    };
}
