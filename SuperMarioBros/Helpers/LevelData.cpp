#include "LevelData.h"

#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/JSONLoader.h"

#include <algorithm>
#include <format>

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

    return levelData;
}

void superMarioBros::LevelData::SaveMapInfo(const std::string& mapName, const MapInfo& mapInfo)
{
    JSONLoader::json data = JSONLoader::Load(LEVEL_DATA_PATH);

    WriteMapInfo(data["maps"][mapName], mapInfo);

    JSONLoader::Save(LEVEL_DATA_PATH, data);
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
