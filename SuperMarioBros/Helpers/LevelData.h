#pragma once
#include <cstdint>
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

    struct MazeLoopInfo
    {
        int triggerColumn{};
        int firstPassRow{};
        int lastPassRow{};
        int repeatColumn{};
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
        std::string background = "background.png";
        std::string bowserDisguise;
    };

    struct LevelEntry
    {
        std::string name;
        std::string map;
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
        [[nodiscard]] static AreaTheme StringToAreaTheme(const std::string& theme);
        [[nodiscard]] static std::string AreaThemeToString(AreaTheme theme);
    };
}
