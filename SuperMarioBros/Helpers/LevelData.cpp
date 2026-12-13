#include "LevelData.h"

#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/JSONLoader.h"
#include "../Singletons/GameData.h"

#include <algorithm>
#include <filesystem>
#include <format>
#include <sstream>
#include <string_view>
#include <unordered_set>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// todo: replace the manual level data parsing with C++26 static reflection once MSVC supports it
namespace
{
    sf::Vector2i ParseCell(const JSONLoader::json& cellData)
    {
        return sf::Vector2i{ cellData.at(0).get<int>(), cellData.at(1).get<int>() };
    }

    superMarioBros::WarpExitType ParseExitType(const std::string& exitType)
    {
        if (exitType == "Drop")
            return superMarioBros::WarpExitType::Drop;
        if (exitType == "RiseFromPipe")
            return superMarioBros::WarpExitType::RiseFromPipe;

        throw std::runtime_error("Invalid warp exit type in level data: " + exitType);
    }

    superMarioBros::WarpEntrance ParseEntrance(const JSONLoader::json& entranceData)
    {
        return superMarioBros::WarpEntrance{ .cell = ParseCell(entranceData.at("cell")), .direction = diji::Helpers::StringToDirection(entranceData.at("enter").get<std::string>()) };
    }

    superMarioBros::WarpArrival ParseArrival(const JSONLoader::json& arrivalData)
    {
        return superMarioBros::WarpArrival{ .cell = ParseCell(arrivalData.at("cell")), .exitType = ParseExitType(arrivalData.at("exit").get<std::string>()) };
    }

    superMarioBros::MapInfo ParseMapInfo(const JSONLoader::json& mapData)
    {
        superMarioBros::MapInfo mapInfo;
        mapInfo.file = mapData.at("file").get<std::string>();
        const std::string type = mapData.value("type", std::string{});
        if (type == "Bonus")
            mapInfo.type = superMarioBros::MapType::Bonus;
        else if (type == "Exit")
            mapInfo.type = superMarioBros::MapType::Exit;

        mapInfo.theme = superMarioBros::LevelData::StringToAreaTheme(mapData.value("theme", std::string{ "overworld" }));
        mapInfo.background = mapData.value("background", std::string{ mapInfo.type == superMarioBros::MapType::Bonus ? "black" : "background.png" });
        mapInfo.bowserDisguise = mapData.value("bowserDisguise", std::string{});
        mapInfo.music = mapData.value("music", std::string{});
        mapInfo.lockCamera = mapData.value("lockCamera", false);
        mapInfo.hardMode = mapData.value("hardMode", false);
        mapInfo.bowserAttack = superMarioBros::LevelData::StringToBowserAttack(mapData.value("bowserAttack", std::string{ "fire" }));

        if (mapData.contains("start"))
            mapInfo.start = ParseCell(mapData.at("start"));

        if (mapData.contains("arrival"))
            mapInfo.arrival = ParseArrival(mapData.at("arrival"));

        if (mapData.contains("exit"))
            mapInfo.exit = ParseEntrance(mapData.at("exit"));

        if (mapData.contains("dropZone"))
            mapInfo.dropZoneMarker = ParseCell(mapData.at("dropZone"));

        if (mapData.contains("warps"))
        {
            for (const auto& warpData : mapData.at("warps"))
            {
                mapInfo.warps.push_back(superMarioBros::WarpInfo
                {
                    .entrance = ParseEntrance(warpData.at("entrance")),
                    .targetMap = warpData.value("map", std::string{}),
                    .targetLevel = warpData.value("level", std::string{}),
                    .returnPoint = warpData.contains("return") ? std::optional{ ParseArrival(warpData.at("return")) } : std::nullopt
                });
            }
        }

        if (mapData.contains("platforms"))
        {
            for (const auto& platformData : mapData.at("platforms"))
            {
                const std::string direction = platformData.at("direction").get<std::string>();
                mapInfo.platforms.push_back(superMarioBros::PlatformInfo
                {
                    .cell = ParseCell(platformData.at("cell")),
                    .direction = direction == "None" ? diji::Directions::None : diji::Helpers::StringToDirection(direction),
                    .range = platformData.at("range").get<int>()
                });
            }
        }

        if (mapData.contains("balanceLifts"))
        {
            for (const auto& balanceLiftData : mapData.at("balanceLifts"))
            {
                mapInfo.balanceLifts.push_back(superMarioBros::BalanceLiftInfo
                {
                    .left = ParseCell(balanceLiftData.at("left")),
                    .right = ParseCell(balanceLiftData.at("right"))
                });
            }
        }

        if (mapData.contains("hardEnemies"))
        {
            for (const auto& hardEnemyData : mapData.at("hardEnemies"))
                mapInfo.hardEnemies.push_back(ParseCell(hardEnemyData));
        }

        if (mapData.contains("castleWalls"))
        {
            for (const auto& castleWallData : mapData.at("castleWalls"))
            {
                mapInfo.castleWalls.push_back(superMarioBros::CastleWallInfo
                {
                    .firstColumn = castleWallData.at("firstColumn").get<int>(),
                    .lastColumn = castleWallData.at("lastColumn").get<int>()
                });
            }
        }

        if (mapData.contains("backgroundCovers"))
        {
            for (const auto& backgroundCoverData : mapData.at("backgroundCovers"))
            {
                mapInfo.backgroundCovers.push_back(superMarioBros::BackgroundCoverInfo
                {
                    .cell = ParseCell(backgroundCoverData.at("cell")),
                    .tile = backgroundCoverData.at("tile").get<superMarioBros::TileId>()
                });
            }
        }

        if (mapData.contains("fireBars"))
        {
            for (const auto& fireBarData : mapData.at("fireBars"))
            {
                mapInfo.fireBars.push_back(superMarioBros::FireBarInfo
                {
                    .cell = ParseCell(fireBarData.at("cell")),
                    .isClockwise = fireBarData.at("isClockwise").get<bool>(),
                    .isFast = fireBarData.at("isFast").get<bool>(),
                    .isLong = fireBarData.at("isLong").get<bool>()
                });
            }
        }

        if (mapData.contains("mazeLoops"))
        {
            for (const auto& mazeLoopData : mapData.at("mazeLoops"))
            {
                superMarioBros::MazeLoopInfo mazeLoop
                {
                    .triggerColumn = mazeLoopData.at("triggerColumn").get<int>(),
                    .repeatColumn = mazeLoopData.at("repeatColumn").get<int>()
                };

                for (const auto& segmentData : mazeLoopData.at("path"))
                {
                    const int firstColumn = segmentData.at("firstColumn").get<int>();
                    const int lastColumn = segmentData.at("lastColumn").get<int>();
                    const int firstRow = segmentData.at("firstRow").get<int>();
                    const int lastRow = segmentData.at("lastRow").get<int>();
                    for (int column = firstColumn; column <= lastColumn; ++column)
                        mazeLoop.path.push_back(superMarioBros::MazeLoopPathColumn{ .column = column, .firstRow = firstRow, .lastRow = lastRow });
                }

                for (size_t index = 1; index < mazeLoop.path.size(); ++index)
                {
                    if (mazeLoop.path[index].column != mazeLoop.path[index - 1].column + 1)
                        throw std::runtime_error(std::format("The path of the repeat zone ending at column {} is not continuous.", mazeLoop.triggerColumn));
                }

                mapInfo.mazeLoops.push_back(mazeLoop);
            }
        }

        return mapInfo;
    }

    JSONLoader::json WriteCell(const sf::Vector2i& cell)
    {
        return JSONLoader::json::array({ cell.x, cell.y });
    }

    std::string WriteExitType(const superMarioBros::WarpExitType exitType)
    {
        switch (exitType)
        {
        case superMarioBros::WarpExitType::Drop:
            return "Drop";
        case superMarioBros::WarpExitType::RiseFromPipe:
            return "RiseFromPipe";
        }

        throw std::runtime_error("Cannot save a warp with an unknown exit type.");
    }

    JSONLoader::json WriteEntrance(const superMarioBros::WarpEntrance& entrance)
    {
        return JSONLoader::json{ { "cell", WriteCell(entrance.cell) }, { "enter", diji::Helpers::DirectionToString(entrance.direction) } };
    }

    JSONLoader::json WriteArrival(const superMarioBros::WarpArrival& arrival)
    {
        return JSONLoader::json{ { "cell", WriteCell(arrival.cell) }, { "exit", WriteExitType(arrival.exitType) } };
    }

    void WriteMapInfo(JSONLoader::json& mapData, const superMarioBros::MapInfo& mapInfo)
    {
        mapData["file"] = mapInfo.file;

        switch (mapInfo.type)
        {
        case superMarioBros::MapType::Bonus:
            mapData["type"] = "Bonus";
            break;
        case superMarioBros::MapType::Exit:
            mapData["type"] = "Exit";
            break;
        case superMarioBros::MapType::Level:
            mapData.erase("type");
            break;
        }

        if (mapInfo.theme == superMarioBros::AreaTheme::Overworld)
            mapData.erase("theme");
        else
            mapData["theme"] = superMarioBros::LevelData::AreaThemeToString(mapInfo.theme);

        mapData["background"] = mapInfo.background;

        if (mapInfo.bowserDisguise.empty())
            mapData.erase("bowserDisguise");
        else
            mapData["bowserDisguise"] = mapInfo.bowserDisguise;

        if (mapInfo.music.empty())
            mapData.erase("music");
        else
            mapData["music"] = mapInfo.music;

        if (mapInfo.lockCamera)
            mapData["lockCamera"] = true;
        else
            mapData.erase("lockCamera");

        if (mapInfo.hardMode)
            mapData["hardMode"] = true;
        else
            mapData.erase("hardMode");

        if (mapInfo.bowserAttack == superMarioBros::BowserAttack::Fire)
            mapData.erase("bowserAttack");
        else
            mapData["bowserAttack"] = superMarioBros::LevelData::BowserAttackToString(mapInfo.bowserAttack);

        if (mapInfo.start.has_value())
            mapData["start"] = WriteCell(mapInfo.start.value());
        else
            mapData.erase("start");

        if (mapInfo.arrival.has_value())
            mapData["arrival"] = WriteArrival(mapInfo.arrival.value());
        else
            mapData.erase("arrival");

        if (mapInfo.exit.has_value())
            mapData["exit"] = WriteEntrance(mapInfo.exit.value());
        else
            mapData.erase("exit");

        if (mapInfo.dropZoneMarker.has_value())
            mapData["dropZone"] = WriteCell(mapInfo.dropZoneMarker.value());
        else
            mapData.erase("dropZone");

        if (mapInfo.platforms.empty())
        {
            mapData.erase("platforms");
        }
        else
        {
            JSONLoader::json platformsData = JSONLoader::json::array();
            for (const superMarioBros::PlatformInfo& platform : mapInfo.platforms)
            {
                const std::string direction = platform.direction == diji::Directions::None ? "None" : diji::Helpers::DirectionToString(platform.direction);
                platformsData.push_back(JSONLoader::json{ { "cell", WriteCell(platform.cell) }, { "direction", direction }, { "range", platform.range } });
            }

            mapData["platforms"] = platformsData;
        }

        if (mapInfo.balanceLifts.empty())
        {
            mapData.erase("balanceLifts");
        }
        else
        {
            JSONLoader::json balanceLiftsData = JSONLoader::json::array();
            for (const superMarioBros::BalanceLiftInfo& balanceLift : mapInfo.balanceLifts)
                balanceLiftsData.push_back(JSONLoader::json{ { "left", WriteCell(balanceLift.left) }, { "right", WriteCell(balanceLift.right) } });

            mapData["balanceLifts"] = balanceLiftsData;
        }

        if (mapInfo.hardEnemies.empty())
        {
            mapData.erase("hardEnemies");
        }
        else
        {
            JSONLoader::json hardEnemiesData = JSONLoader::json::array();
            for (const sf::Vector2i& hardEnemy : mapInfo.hardEnemies)
                hardEnemiesData.push_back(WriteCell(hardEnemy));

            mapData["hardEnemies"] = hardEnemiesData;
        }

        if (mapInfo.castleWalls.empty())
        {
            mapData.erase("castleWalls");
        }
        else
        {
            JSONLoader::json castleWallsData = JSONLoader::json::array();
            for (const superMarioBros::CastleWallInfo& castleWall : mapInfo.castleWalls)
                castleWallsData.push_back(JSONLoader::json{ { "firstColumn", castleWall.firstColumn }, { "lastColumn", castleWall.lastColumn } });

            mapData["castleWalls"] = castleWallsData;
        }

        if (mapInfo.backgroundCovers.empty())
        {
            mapData.erase("backgroundCovers");
        }
        else
        {
            JSONLoader::json backgroundCoversData = JSONLoader::json::array();
            for (const superMarioBros::BackgroundCoverInfo& backgroundCover : mapInfo.backgroundCovers)
                backgroundCoversData.push_back(JSONLoader::json{ { "cell", WriteCell(backgroundCover.cell) }, { "tile", backgroundCover.tile } });

            mapData["backgroundCovers"] = backgroundCoversData;
        }

        if (mapInfo.fireBars.empty())
        {
            mapData.erase("fireBars");
        }
        else
        {
            JSONLoader::json fireBarsData = JSONLoader::json::array();
            for (const superMarioBros::FireBarInfo& fireBar : mapInfo.fireBars)
                fireBarsData.push_back(JSONLoader::json{ { "cell", WriteCell(fireBar.cell) }, { "isClockwise", fireBar.isClockwise }, { "isFast", fireBar.isFast }, { "isLong", fireBar.isLong } });

            mapData["fireBars"] = fireBarsData;
        }

        if (mapInfo.mazeLoops.empty())
        {
            mapData.erase("mazeLoops");
        }
        else
        {
            JSONLoader::json mazeLoopsData = JSONLoader::json::array();
            for (const superMarioBros::MazeLoopInfo& mazeLoop : mapInfo.mazeLoops)
            {
                JSONLoader::json pathData = JSONLoader::json::array();
                for (const superMarioBros::MazeLoopPathColumn& pathColumn : mazeLoop.path)
                {
                    const bool isContinuingSegment = pathData.empty() == false
                        && pathData.back().at("firstRow").get<int>() == pathColumn.firstRow
                        && pathData.back().at("lastRow").get<int>() == pathColumn.lastRow;

                    if (isContinuingSegment)
                        pathData.back()["lastColumn"] = pathColumn.column;
                    else
                        pathData.push_back(JSONLoader::json{ { "firstColumn", pathColumn.column }, { "lastColumn", pathColumn.column }, { "firstRow", pathColumn.firstRow }, { "lastRow", pathColumn.lastRow } });
                }

                mazeLoopsData.push_back(JSONLoader::json{ { "triggerColumn", mazeLoop.triggerColumn }, { "repeatColumn", mazeLoop.repeatColumn }, { "path", pathData } });
            }

            mapData["mazeLoops"] = mazeLoopsData;
        }

        if (mapInfo.warps.empty())
        {
            mapData.erase("warps");
            return;
        }

        JSONLoader::json warpsData = JSONLoader::json::array();
        for (const superMarioBros::WarpInfo& warp : mapInfo.warps)
        {
            JSONLoader::json warpData{ { "entrance", WriteEntrance(warp.entrance) } };
            if (warp.targetMap.empty() == false)
                warpData["map"] = warp.targetMap;

            if (warp.targetLevel.empty() == false)
                warpData["level"] = warp.targetLevel;

            if (warp.returnPoint.has_value())
                warpData["return"] = WriteArrival(warp.returnPoint.value());

            warpsData.push_back(warpData);
        }

        mapData["warps"] = warpsData;
    }

    const std::string LEVEL_FILE_FORMAT = "SuperMarioBrosLevel";
    constexpr int LEVEL_FILE_VERSION = 1;

    struct ImportedMap
    {
        std::string name;
        superMarioBros::MapInfo info;
        std::string levelText;
    };

    std::string ReadTextFile(const std::string& filepath)
    {
        std::ifstream file(filepath);
        if (file.is_open() == false)
            throw std::runtime_error("Could not open level file: " + filepath);

        std::ostringstream contents;
        contents << file.rdbuf();
        return contents.str();
    }

    bool IsValidMapName(const std::string& name, const int maxLength)
    {
        if (name.empty() || static_cast<int>(name.size()) > maxLength)
            return false;

        return std::ranges::all_of(name, [](const char character)
        {
            return character >= ' ' && character <= '~' && std::string_view{ "\\/:*?\"<>|" }.find(character) == std::string_view::npos;
        });
    }

    std::string GetLevelTextError(const std::string& levelText, const int rows, const int maxColumns)
    {
        std::vector<std::string> lines;
        std::istringstream stream(levelText);
        for (std::string line; std::getline(stream, line);)
        {
            if (line.empty() == false && line.back() == '\r')
                line.pop_back();

            if (line.empty() == false)
                lines.push_back(line);
        }

        if (static_cast<int>(lines.size()) != rows)
            return "Level file has the wrong level height";

        int columns = -1;
        for (const std::string& line : lines)
        {
            int lineColumns = 0;
            std::istringstream lineStream(line);
            for (std::string tile; lineStream >> tile;)
            {
                if (tile.size() != 3 || std::ranges::all_of(tile, [](const char character) { return character >= '0' && character <= '9'; }) == false)
                    return "Level file has an unknown tile";

                ++lineColumns;
            }

            if (columns != -1 && lineColumns != columns)
                return "Level file rows have different lengths";

            columns = lineColumns;
        }

        if (columns < 1 || columns > maxColumns)
            return "Level file is too wide";

        return {};
    }

    std::string GetUniqueMapName(const std::string& name, const std::unordered_map<std::string, superMarioBros::MapInfo>& existingMaps, const std::unordered_set<std::string>& reservedNames, const int maxLength)
    {
        std::string candidate = name;
        for (int index = 2; existingMaps.contains(candidate) || reservedNames.contains(candidate); ++index)
        {
            const std::string suffix = " " + std::to_string(index);
            candidate = name.substr(0, static_cast<size_t>(maxLength) - suffix.size()) + suffix;
        }

        return candidate;
    }
}

superMarioBros::LevelDataFile superMarioBros::LevelData::Load()
{
    const JSONLoader::json data = JSONLoader::Load(LEVEL_DATA_PATH);

    LevelDataFile levelData;
    levelData.transitionMap = data.at("transitionMap").get<std::string>();

    for (const auto& levelEntryData : data.at("levels"))
        levelData.levels.push_back(LevelEntry{ .name = levelEntryData.at("name").get<std::string>(), .map = levelEntryData.at("map").get<std::string>(), .hasTransition = levelEntryData.value("transition", false) });

    for (const auto& mapItem : data.at("maps").items())
        levelData.maps[mapItem.key()] = ParseMapInfo(mapItem.value());

#ifdef __EMSCRIPTEN__
    if (std::filesystem::exists(CUSTOM_LEVEL_DATA_PATH))
    {
        const JSONLoader::json customData = JSONLoader::Load(CUSTOM_LEVEL_DATA_PATH);
        for (const auto& mapItem : customData.at("maps").items())
            levelData.maps[mapItem.key()] = ParseMapInfo(mapItem.value());
    }
#endif

    return levelData;
}

void superMarioBros::LevelData::SaveMapInfo(const std::string& mapName, const MapInfo& mapInfo)
{
#ifdef __EMSCRIPTEN__
    std::filesystem::create_directories(CUSTOM_MAPS_PATH);
    JSONLoader::json data = std::filesystem::exists(CUSTOM_LEVEL_DATA_PATH) ? JSONLoader::Load(CUSTOM_LEVEL_DATA_PATH) : JSONLoader::json{ { "maps", JSONLoader::json::object() } };

    if (data["maps"].contains(mapName) == false)
    {
        const JSONLoader::json shippedData = JSONLoader::Load(LEVEL_DATA_PATH);
        if (shippedData.at("maps").contains(mapName))
            data["maps"][mapName] = shippedData.at("maps").at(mapName);
    }

    WriteMapInfo(data["maps"][mapName], mapInfo);

    JSONLoader::Save(CUSTOM_LEVEL_DATA_PATH, data);
#else
    JSONLoader::json data = JSONLoader::Load(LEVEL_DATA_PATH);

    WriteMapInfo(data["maps"][mapName], mapInfo);

    JSONLoader::Save(LEVEL_DATA_PATH, data);
#endif
}

std::string superMarioBros::LevelData::GetMapFilePath(const std::string& file)
{
#ifdef __EMSCRIPTEN__
    if (std::filesystem::exists(CUSTOM_MAPS_PATH + file))
        return CUSTOM_MAPS_PATH + file;
#endif

    return MAPS_PATH + file;
}

std::string superMarioBros::LevelData::GetMapSavePath(const std::string& file)
{
#ifdef __EMSCRIPTEN__
    std::filesystem::create_directories(CUSTOM_MAPS_PATH);
    return CUSTOM_MAPS_PATH + file;
#else
    return MAPS_PATH + file;
#endif
}

#ifdef __EMSCRIPTEN__
void superMarioBros::LevelData::SaveUploadKey(const std::string& code, const std::string& deleteKey)
{
    JSONLoader::json keys = std::filesystem::exists(UPLOAD_KEYS_PATH) ? JSONLoader::Load(UPLOAD_KEYS_PATH) : JSONLoader::json::object();
    keys[code] = deleteKey;
    JSONLoader::Save(UPLOAD_KEYS_PATH, keys);
    FlushSavedFiles();
}

std::optional<std::string> superMarioBros::LevelData::GetUploadKey(const std::string& code)
{
    if (std::filesystem::exists(UPLOAD_KEYS_PATH) == false)
        return std::nullopt;

    const JSONLoader::json keys = JSONLoader::Load(UPLOAD_KEYS_PATH);
    if (keys.contains(code) == false || keys.at(code).is_string() == false)
        return std::nullopt;

    return keys.at(code).get<std::string>();
}

void superMarioBros::LevelData::RemoveUploadKey(const std::string& code)
{
    if (std::filesystem::exists(UPLOAD_KEYS_PATH) == false)
        return;

    JSONLoader::json keys = JSONLoader::Load(UPLOAD_KEYS_PATH);
    keys.erase(code);
    JSONLoader::Save(UPLOAD_KEYS_PATH, keys);
    FlushSavedFiles();
}
#endif

void superMarioBros::LevelData::FlushSavedFiles()
{
#ifdef __EMSCRIPTEN__
    EM_ASM(
        FS.syncfs(false, (error) =>
        {
            if (error)
                console.error('Could not store saved files: ' + error);
        });
    );
#endif
}

std::string superMarioBros::LevelData::CreateLevelFile(const std::string& levelName, const MapInfo& mapInfo, const std::string& levelText)
{
    const LevelDataFile levelData = Load();
    const JSONLoader::json shippedMaps = JSONLoader::Load(LEVEL_DATA_PATH).at("maps");

    JSONLoader::json fileData;
    fileData["format"] = LEVEL_FILE_FORMAT;
    fileData["version"] = LEVEL_FILE_VERSION;
    fileData["level"] = levelName;

    JSONLoader::json& mapsData = fileData["maps"];
    const auto addMap = [&mapsData](const std::string& mapName, const MapInfo& info, const std::string& text)
    {
        JSONLoader::json infoData;
        WriteMapInfo(infoData, info);
        infoData.erase("file");
        mapsData[mapName] = JSONLoader::json{ { "info", infoData }, { "tiles", text } };
    };

    addMap(levelName, mapInfo, levelText);

    std::vector<std::string> pendingMaps;
    for (const WarpInfo& warp : mapInfo.warps)
        pendingMaps.push_back(warp.targetMap);

    while (pendingMaps.empty() == false)
    {
        const std::string mapName = pendingMaps.back();
        pendingMaps.pop_back();

        if (mapName.empty() || mapsData.contains(mapName) || shippedMaps.contains(mapName))
            continue;

        const auto it = levelData.maps.find(mapName);
        if (it == levelData.maps.end())
            continue;

        addMap(mapName, it->second, ReadTextFile(GetMapFilePath(it->second.file)));
        for (const WarpInfo& warp : it->second.warps)
            pendingMaps.push_back(warp.targetMap);
    }

    return fileData.dump(4);
}

std::string superMarioBros::LevelData::ImportLevelFile(const std::string& fileText, std::string& importedLevelName)
{
    const EditorData& editorData = GameData::GetInstance().GetEditorData();
    const int levelHeight = GameData::GetInstance().GetWorldData().maxLevelHeight;

    if (static_cast<int>(fileText.size()) > editorData.levelFileMaxBytes)
        return "Level file is too big";

    const JSONLoader::json fileData = JSONLoader::json::parse(fileText, nullptr, false);
    if (fileData.is_discarded() || fileData.is_object() == false || fileData.value("format", std::string{}) != LEVEL_FILE_FORMAT)
        return "This is not a level file";

    if (fileData.value("version", 0) != LEVEL_FILE_VERSION)
        return "Unsupported level file version";

    if (fileData.contains("level") == false || fileData.at("level").is_string() == false || fileData.contains("maps") == false || fileData.at("maps").is_object() == false)
        return "Level file is damaged";

    const std::string levelName = fileData.at("level").get<std::string>();
    const JSONLoader::json& mapsData = fileData.at("maps");
    if (mapsData.contains(levelName) == false)
        return "Level file is damaged";

    if (static_cast<int>(mapsData.size()) > editorData.levelFileMaxMaps)
        return "Level file has too many areas";

    const LevelDataFile levelData = Load();
    const JSONLoader::json shippedMaps = JSONLoader::Load(LEVEL_DATA_PATH).at("maps");

    std::vector<ImportedMap> importedMaps;
    std::unordered_map<std::string, std::string> renamedMaps;
    std::unordered_set<std::string> reservedNames;

    for (const auto& [mapName, mapData] : mapsData.items())
    {
        if (IsValidMapName(mapName, editorData.levelNameMaxLength) == false)
            return "Level file has an invalid area name";

        if (mapData.is_object() == false || mapData.contains("info") == false || mapData.at("info").is_object() == false || mapData.contains("tiles") == false || mapData.at("tiles").is_string() == false)
            return "Level file is damaged";

        MapInfo info;
        try
        {
            JSONLoader::json infoData = mapData.at("info");
            infoData["file"] = std::string{};
            info = ParseMapInfo(infoData);
        }
        catch (const std::exception&)
        {
            return "Level file is damaged";
        }

        const std::string levelText = mapData.at("tiles").get<std::string>();
        if (const std::string levelTextError = GetLevelTextError(levelText, levelHeight, editorData.levelFileMaxColumns); levelTextError.empty() == false)
            return levelTextError;

        const std::string importedName = GetUniqueMapName(mapName, levelData.maps, reservedNames, editorData.levelNameMaxLength);
        reservedNames.insert(importedName);
        renamedMaps[mapName] = importedName;
        importedMaps.push_back(ImportedMap{ .name = importedName, .info = std::move(info), .levelText = levelText });
    }

    const auto mainMap = std::ranges::find(importedMaps, renamedMaps.at(levelName), &ImportedMap::name);
    if (mainMap->info.type != MapType::Level)
        return "Level file does not contain a level";

    for (ImportedMap& importedMap : importedMaps)
    {
        for (WarpInfo& warp : importedMap.info.warps)
        {
            if (warp.targetMap.empty())
                continue;

            if (const auto it = renamedMaps.find(warp.targetMap); it != renamedMaps.end())
                warp.targetMap = it->second;
            else if (shippedMaps.contains(warp.targetMap) == false)
                return "Level file is missing the area " + warp.targetMap;
        }
    }

    for (ImportedMap& importedMap : importedMaps)
    {
        importedMap.info.file = importedMap.name + ".txt";

        std::ofstream file(GetMapSavePath(importedMap.info.file));
        if (file.is_open() == false)
            return "Could not save " + importedMap.name;

        file << importedMap.levelText;
        file.close();

        SaveMapInfo(importedMap.name, importedMap.info);
    }

    FlushSavedFiles();
    importedLevelName = renamedMaps.at(levelName);
    return {};
}

superMarioBros::AreaTheme superMarioBros::LevelData::StringToAreaTheme(const std::string& theme)
{
    if (theme == "overworld")
        return AreaTheme::Overworld;
    if (theme == "underground")
        return AreaTheme::Underground;
    if (theme == "castle")
        return AreaTheme::Castle;
    if (theme == "water")
        return AreaTheme::Water;
    if (theme == "night")
        return AreaTheme::Night;

    throw std::runtime_error("Unknown area theme: " + theme);
}

std::string superMarioBros::LevelData::AreaThemeToString(const AreaTheme theme)
{
    switch (theme)
    {
    case AreaTheme::Overworld:
        return "overworld";
    case AreaTheme::Underground:
        return "underground";
    case AreaTheme::Castle:
        return "castle";
    case AreaTheme::Water:
        return "water";
    case AreaTheme::Night:
        return "night";
    }

    throw std::runtime_error("Unknown area theme.");
}

superMarioBros::BowserAttack superMarioBros::LevelData::StringToBowserAttack(const std::string& attack)
{
    if (attack == "fire")
        return BowserAttack::Fire;
    if (attack == "hammers")
        return BowserAttack::Hammers;
    if (attack == "both")
        return BowserAttack::Both;

    throw std::runtime_error("Unknown bowser attack: " + attack);
}

std::string superMarioBros::LevelData::BowserAttackToString(const BowserAttack attack)
{
    switch (attack)
    {
    case BowserAttack::Fire:
        return "fire";
    case BowserAttack::Hammers:
        return "hammers";
    case BowserAttack::Both:
        return "both";
    }

    throw std::runtime_error("Unknown bowser attack.");
}

bool superMarioBros::LevelData::HasReturningWarp(const MapInfo& mapInfo)
{
    return std::ranges::any_of(mapInfo.warps, [](const WarpInfo& warp)
    {
        return warp.returnPoint.has_value() || warp.entrance.direction == diji::Directions::Up;
    });
}
