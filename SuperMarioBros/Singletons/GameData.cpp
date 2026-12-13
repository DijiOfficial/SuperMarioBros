#include "GameData.h"

#include "Engine/Components/Panel.h"
#include "Engine/Singleton/JSONLoader.h"

#include <cstdint>
#include <ranges>
#include <stdexcept>
#include <type_traits>

namespace
{
    const std::unordered_map<std::string, superMarioBros::TileBuilder> TILE_BUILDER_NAMES =
    {
        { "none", superMarioBros::TileBuilder::None },
        { "ground", superMarioBros::TileBuilder::Ground },
        { "foreground", superMarioBros::TileBuilder::Foreground },
        { "brick", superMarioBros::TileBuilder::Brick },
        { "hiddenBlock", superMarioBros::TileBuilder::HiddenBlock },
        { "luckyBlock", superMarioBros::TileBuilder::LuckyBlock },
        { "usedBlock", superMarioBros::TileBuilder::UsedBlock },
        { "bridge", superMarioBros::TileBuilder::Bridge },
        { "bridgeChain", superMarioBros::TileBuilder::BridgeChain },
        { "axe", superMarioBros::TileBuilder::Axe },
        { "toad", superMarioBros::TileBuilder::Toad },
        { "princess", superMarioBros::TileBuilder::Princess },
        { "bowser", superMarioBros::TileBuilder::Bowser },
        { "springboard", superMarioBros::TileBuilder::Springboard },
        { "goomba", superMarioBros::TileBuilder::Goomba },
        { "koopa", superMarioBros::TileBuilder::Koopa },
        { "piranhaPlant", superMarioBros::TileBuilder::PiranhaPlant },
        { "cheepCheep", superMarioBros::TileBuilder::CheepCheep },
        { "cheepCheepSpawner", superMarioBros::TileBuilder::CheepCheepSpawner },
        { "bowserFlameSpawner", superMarioBros::TileBuilder::BowserFlameSpawner },
        { "blooper", superMarioBros::TileBuilder::Blooper },
        { "podoboo", superMarioBros::TileBuilder::Podoboo },
        { "hammerBro", superMarioBros::TileBuilder::HammerBro },
        { "spiny", superMarioBros::TileBuilder::Spiny },
        { "lakitu", superMarioBros::TileBuilder::Lakitu },
        { "bulletBillCannon", superMarioBros::TileBuilder::BulletBillCannon },
        { "flagPole", superMarioBros::TileBuilder::FlagPole },
        { "castle", superMarioBros::TileBuilder::Castle },
        { "staticCoin", superMarioBros::TileBuilder::StaticCoin },
        { "checkPoint", superMarioBros::TileBuilder::CheckPoint },
        { "platform", superMarioBros::TileBuilder::Platform },
        { "editorTool", superMarioBros::TileBuilder::EditorTool }
    };

    const std::unordered_map<std::string, superMarioBros::TileVariant> TILE_VARIANT_NAMES =
    {
        { "normal", superMarioBros::TileVariant::Normal },
        { "red", superMarioBros::TileVariant::Red },
        { "big", superMarioBros::TileVariant::Big },
        { "buzzyBeetle", superMarioBros::TileVariant::BuzzyBeetle }
    };

    const std::unordered_map<std::string, superMarioBros::BlockItem> BLOCK_ITEM_NAMES =
    {
        { "none", superMarioBros::BlockItem::None },
        { "coin", superMarioBros::BlockItem::Coin },
        { "multiCoin", superMarioBros::BlockItem::MultiCoin },
        { "powerUp", superMarioBros::BlockItem::PowerUp },
        { "star", superMarioBros::BlockItem::Star },
        { "oneUp", superMarioBros::BlockItem::OneUp },
        { "vine", superMarioBros::BlockItem::Vine }
    };

    const std::unordered_map<std::string, superMarioBros::PlatformBehaviour> PLATFORM_BEHAVIOUR_NAMES =
    {
        { "moving", superMarioBros::PlatformBehaviour::Moving },
        { "drop", superMarioBros::PlatformBehaviour::Drop },
        { "balance", superMarioBros::PlatformBehaviour::Balance }
    };

    const std::unordered_map<std::string, superMarioBros::EnemyFrenzy> ENEMY_FRENZY_NAMES =
    {
        { "swimmingCheepCheep", superMarioBros::EnemyFrenzy::SwimmingCheepCheep },
        { "flyingCheepCheep", superMarioBros::EnemyFrenzy::FlyingCheepCheep },
        { "bulletBill", superMarioBros::EnemyFrenzy::BulletBill }
    };

    const std::unordered_map<std::string, superMarioBros::PaletteSheet> PALETTE_SHEET_NAMES =
    {
        { "tiles", superMarioBros::PaletteSheet::Tiles },
        { "enemies", superMarioBros::PaletteSheet::Enemies }
    };

    JSONLoader::json LoadDataFile(const std::string& fileName)
    {
        return JSONLoader::Load(superMarioBros::DATA_PATH + fileName);
    }

    sf::Vector2f ReadVector2f(const JSONLoader::json& data, const std::string& key)
    {
        const JSONLoader::json& values = data.at(key);
        return sf::Vector2f{ values.at(0).get<float>(), values.at(1).get<float>() };
    }

    sf::Color ReadColor(const JSONLoader::json& data, const std::string& key)
    {
        const JSONLoader::json& values = data.at(key);
        return sf::Color{ values.at(0).get<std::uint8_t>(), values.at(1).get<std::uint8_t>(), values.at(2).get<std::uint8_t>() };
    }

    sf::Color ReadColor(const JSONLoader::json& values)
    {
        return sf::Color{ values.at(0).get<std::uint8_t>(), values.at(1).get<std::uint8_t>(), values.at(2).get<std::uint8_t>() };
    }

    sf::Vector2i ReadVector2i(const JSONLoader::json& values)
    {
        return sf::Vector2i{ values.at(0).get<int>(), values.at(1).get<int>() };
    }

    template <typename EnumType>
    EnumType ReadEnum(const JSONLoader::json& data, const std::string& key, const std::unordered_map<std::string, EnumType>& names, const std::type_identity_t<std::optional<EnumType>> defaultValue)
    {
        if (defaultValue.has_value() && data.contains(key) == false)
            return defaultValue.value();

        const std::string name = data.at(key).get<std::string>();
        const auto it = names.find(name);
        if (it == names.end())
            throw std::runtime_error("Unknown " + key + " '" + name + "' in tiles.json.");

        return it->second;
    }
}

void superMarioBros::GameData::Load()
{
    LoadWorldData();
    LoadPlayerData();
    LoadEnemyData();
    LoadPowerUpData();
    LoadBlockData();
    LoadPlatformData();
    LoadCastleData();
    LoadFireBarData();
    LoadBackgroundData();
    LoadCastleEndingData();
    LoadBowserData();
    LoadSpringboardData();
    LoadAirBubbleData();
    LoadVineData();
    LoadHudData();
    LoadEditorData();
    LoadTileData();
    LoadPaletteData();
    LoadMusicData();
}

const superMarioBros::ColourSwaps* superMarioBros::GameData::FindColourSwaps(const std::string& texturePath, const AreaTheme theme) const
{
    const auto textureIt = m_TextureColourSwaps.find(texturePath);
    if (textureIt == m_TextureColourSwaps.end())
        return nullptr;

    const auto themeIt = textureIt->second.find(theme);
    return themeIt != textureIt->second.end() ? &themeIt->second : nullptr;
}

const superMarioBros::BackgroundData& superMarioBros::GameData::GetBackgroundData(const std::string& background) const
{
    const auto it = m_Backgrounds.find(background);
    if (it == m_Backgrounds.end())
        throw std::runtime_error("No settings for background " + background + " in backgrounds.json.");

    return it->second;
}

const std::string& superMarioBros::GameData::GetThemeMusic(const AreaTheme theme) const
{
    const auto it = m_ThemeMusic.find(theme);
    if (it == m_ThemeMusic.end())
        throw std::runtime_error("No music set for area theme " + LevelData::AreaThemeToString(theme) + " in music.json.");

    return it->second;
}

int superMarioBros::GameData::GetThemeFrameRow(const std::string& texturePath, const AreaTheme theme) const
{
    const auto textureIt = m_TextureFrameRows.find(texturePath);
    if (textureIt == m_TextureFrameRows.end())
        return 0;

    const auto themeIt = textureIt->second.find(theme);
    return themeIt != textureIt->second.end() ? themeIt->second : 0;
}

const superMarioBros::CellColourSwaps* superMarioBros::GameData::FindCellColourSwaps(const std::string& texturePath, const AreaTheme theme) const
{
    const auto textureIt = m_TextureCellColourSwaps.find(texturePath);
    if (textureIt == m_TextureCellColourSwaps.end())
        return nullptr;

    const auto themeIt = textureIt->second.find(theme);
    return themeIt != textureIt->second.end() ? &themeIt->second : nullptr;
}

const std::vector<superMarioBros::CellCopy>* superMarioBros::GameData::FindCellCopies(const std::string& texturePath, const AreaTheme theme) const
{
    const auto textureIt = m_TextureCellCopies.find(texturePath);
    if (textureIt == m_TextureCellCopies.end())
        return nullptr;

    const auto themeIt = textureIt->second.find(theme);
    return themeIt != textureIt->second.end() ? &themeIt->second : nullptr;
}

const superMarioBros::TileInfo& superMarioBros::GameData::GetTileInfo(const TileId tileId) const
{
    const auto it = m_Tiles.find(tileId);
    if (it == m_Tiles.end())
        throw std::runtime_error("Unknown tile id '" + std::to_string(tileId) + "', add it to tiles.json.");

    return it->second;
}

const superMarioBros::TileInfo* superMarioBros::GameData::FindTileInfo(const TileId tileId) const
{
    const auto it = m_Tiles.find(tileId);
    return it != m_Tiles.end() ? &it->second : nullptr;
}

std::optional<superMarioBros::TileId> superMarioBros::GameData::FindItemBlockTileId(const TileBuilder builder, const BlockItem item) const
{
    for (const TileInfo& tile : m_Tiles | std::views::values)
    {
        if (tile.builder == builder && tile.item == item && tile.editorOverlayCells.empty() == false)
            return tile.id;
    }

    if (item == BlockItem::MultiCoin)
        return FindItemBlockTileId(builder, BlockItem::Coin);

    return std::nullopt;
}

void superMarioBros::GameData::LoadWorldData()
{
    const JSONLoader::json data = LoadDataFile("world.json");

    m_WorldData = WorldData
    {
        .tileSize = data.at("tileSize").get<float>(),
        .maxLevelHeight = data.at("maxLevelHeight").get<int>(),
        .nesPixelsPerTile = data.at("nesPixelsPerTile").get<float>(),
        .arenaSize = ReadVector2f(data, "arenaSize"),
        .arenaTopOffset = data.at("arenaTopOffset").get<float>(),
        .gravity = ReadVector2f(data, "gravity"),
        .skyColor = ReadColor(data, "skyColor"),
        .bonusAreaColumnOffset = data.at("bonusAreaColumnOffset").get<int>(),
        .bonusAreaGapColumns = data.at("bonusAreaGapColumns").get<int>(),
        .enemyActivationDistance = data.at("enemyActivationDistance").get<int>(),
        .objectActivationDistance = data.at("objectActivationDistance").get<float>(),
        .coinRenderLayer = data.at("coinRenderLayer").get<int>(),
        .enemyRenderLayer = data.at("enemyRenderLayer").get<int>(),
        .playerRenderLayer = data.at("playerRenderLayer").get<int>(),
        .fireBarRenderLayer = data.at("fireBarRenderLayer").get<int>(),
        .killPlaneY = data.at("killPlaneY").get<float>(),
        .vineAreaKillPlaneY = data.at("vineAreaKillPlaneY").get<float>(),
        .waterKillPlaneY = data.at("waterKillPlaneY").get<float>(),
        .firstPlayerMilestone = data.at("firstPlayerMilestone").get<int>(),
        .backgroundBottomRow = data.at("backgroundBottomRow").get<int>(),
        .fireworksSpawnArea = ReadVector2f(data, "fireworksSpawnArea"),
        .castleWallTopRow = data.at("castleWallTopRow").get<int>(),
        .castleWallBottomRow = data.at("castleWallBottomRow").get<int>(),
        .castleWallTopCell = ReadVector2i(data.at("castleWallTopCell")),
        .castleWallBrickCell = ReadVector2i(data.at("castleWallBrickCell"))
    };

    m_WorldData.nesPixelSize = m_WorldData.tileSize / m_WorldData.nesPixelsPerTile;

    const float arenaTop = -(m_WorldData.tileSize * static_cast<float>(m_WorldData.maxLevelHeight) * 0.5f + m_WorldData.arenaTopOffset);
    m_WorldData.arenaBounds = sf::FloatRect{ sf::Vector2f{ 0.0f, arenaTop }, m_WorldData.arenaSize };
}

void superMarioBros::GameData::LoadPlayerData()
{
    const JSONLoader::json data = LoadDataFile("player.json");

    m_PlayerData = PlayerData
    {
        .spriteFrameTime = data.at("spriteFrameTime").get<float>(),
        .spriteScale = data.at("spriteScale").get<float>(),
        .width = data.at("width").get<float>(),
        .height = data.at("height").get<float>(),
        .bigHeight = data.at("bigHeight").get<float>(),
        .mass = data.at("mass").get<float>(),
        .staticFriction = data.at("staticFriction").get<float>(),
        .kineticFriction = data.at("kineticFriction").get<float>(),
        .colliderMaxVelocity = ReadVector2f(data, "colliderMaxVelocity"),
        .baseMaxVelocity = ReadVector2f(data, "baseMaxVelocity"),
        .sprintMaxVelocity = ReadVector2f(data, "sprintMaxVelocity"),
        .baseAcceleration = data.at("baseAcceleration").get<float>(),
        .sprintAcceleration = data.at("sprintAcceleration").get<float>(),
        .jumpForce = data.at("jumpForce").get<float>(),
        .maxJumpTime = data.at("maxJumpTime").get<float>(),
        .minJumpTime = data.at("minJumpTime").get<float>(),
        .jumpBufferTime = data.at("jumpBufferTime").get<float>(),
        .pipeEntryBufferTime = data.at("pipeEntryBufferTime").get<float>(),
        .sprintDecelerationTime = data.at("sprintDecelerationTime").get<float>(),
        .fireballCooldown = data.at("fireballCooldown").get<float>(),
        .ceilingPushSpeed = data.at("ceilingPushSpeed").get<float>(),
        .stompThreshold = data.at("stompThreshold").get<float>(),
        .rayEdgeInset = data.at("rayEdgeInset").get<float>(),
        .groundRayInset = data.at("groundRayInset").get<float>(),
        .stompRayInset = data.at("stompRayInset").get<float>(),
        .headRayInset = data.at("headRayInset").get<float>(),
        .jumpStartHeadCheckFrames = data.at("jumpStartHeadCheckFrames").get<int>(),
        .jumpStartHeadReach = data.at("jumpStartHeadReach").get<float>(),
        .jumpStartHeadProbeWidth = data.at("jumpStartHeadProbeWidth").get<float>(),
        .gapBridgeDistance = data.at("gapBridgeDistance").get<float>(),
        .gapBridgeMinSpeed = data.at("gapBridgeMinSpeed").get<float>(),
        .deathBumpStrength = data.at("deathBumpStrength").get<float>(),
        .pipeTransitionDuration = data.at("pipeTransitionDuration").get<float>(),
        .pipeBlackScreenDuration = data.at("pipeBlackScreenDuration").get<float>(),
        .pipeTravelDistanceMultiplier = data.at("pipeTravelDistanceMultiplier").get<float>(),
        .starFlashSpeed = data.at("starFlashSpeed").get<float>(),
        .flagSlideTimePerUnit = data.at("flagSlideTimePerUnit").get<float>(),
        .castleWalkSpeed = data.at("castleWalkSpeed").get<float>(),
        .castleWalkDefaultDistance = data.at("castleWalkDefaultDistance").get<float>(),
        .flagPoints = data.at("flagPoints").get<std::vector<int>>(),
        .flagPointHeights = data.at("flagPointHeights").get<std::vector<float>>(),
        .debugRandomImpulse = data.at("debugRandomImpulse").get<float>()
    };

    const JSONLoader::json& swimData = data.at("swim");
    m_PlayerData.swim = SwimData
    {
        .strokeSpeed = swimData.at("strokeSpeed").get<float>(),
        .riseGravity = swimData.at("riseGravity").get<float>(),
        .fallGravity = swimData.at("fallGravity").get<float>(),
        .surfaceGravity = swimData.at("surfaceGravity").get<float>(),
        .maxFallSpeed = swimData.at("maxFallSpeed").get<float>(),
        .maxSpeedX = swimData.at("maxSpeedX").get<float>(),
        .groundMaxSpeedX = swimData.at("groundMaxSpeedX").get<float>(),
        .surfaceY = swimData.at("surfaceY").get<float>(),
        .controlCutoffY = swimData.at("controlCutoffY").get<float>(),
        .strokeDuration = swimData.at("strokeDuration").get<float>(),
        .armFastFrameTime = swimData.at("armFastFrameTime").get<float>(),
        .armSlowFrameTime = swimData.at("armSlowFrameTime").get<float>(),
        .armFastSpeedThreshold = swimData.at("armFastSpeedThreshold").get<float>(),
        .kickFrameTime = swimData.at("kickFrameTime").get<float>(),
        .strokeSound = swimData.at("strokeSound").get<std::string>(),
        .headBumpSpeed = swimData.at("headBumpSpeed").get<float>(),
        .headBumpSound = swimData.at("headBumpSound").get<std::string>(),
        .currentEdgeMargin = swimData.at("currentEdgeMargin").get<float>(),
        .currentPullSpeed = swimData.at("currentPullSpeed").get<float>(),
        .currentDownForce = swimData.at("currentDownForce").get<float>(),
        .currentMaxFallSpeed = swimData.at("currentMaxFallSpeed").get<float>(),
        .currentStrokeSpeed = swimData.at("currentStrokeSpeed").get<float>(),
        .currentRiseGravity = swimData.at("currentRiseGravity").get<float>(),
        .currentFallGravity = swimData.at("currentFallGravity").get<float>()
    };
}

void superMarioBros::GameData::LoadEnemyData()
{
    const JSONLoader::json enemyData = LoadDataFile("enemy.json");
    m_EnemyData = EnemyData
    {
        .baseSpeed = enemyData.at("baseSpeed").get<float>(),
        .swimmingDeathGravity = enemyData.at("swimmingDeathGravity").get<float>(),
        .swimmingDeathMaxFallSpeed = enemyData.at("swimmingDeathMaxFallSpeed").get<float>()
    };

    const JSONLoader::json goombaData = LoadDataFile("goomba.json");
    m_GoombaData = GoombaData
    {
        .hitbox = ReadVector2f(goombaData, "hitbox"),
        .mass = goombaData.at("mass").get<float>(),
        .staticFriction = goombaData.at("staticFriction").get<float>(),
        .kineticFriction = goombaData.at("kineticFriction").get<float>(),
        .maxVelocity = ReadVector2f(goombaData, "maxVelocity"),
        .bumpImpulse = ReadVector2f(goombaData, "bumpImpulse"),
        .stompDespawnTime = goombaData.at("stompDespawnTime").get<float>()
    };

    const JSONLoader::json koopaData = LoadDataFile("koopa.json");
    m_KoopaData = KoopaData
    {
        .hitbox = ReadVector2f(koopaData, "hitbox"),
        .mass = koopaData.at("mass").get<float>(),
        .staticFriction = koopaData.at("staticFriction").get<float>(),
        .kineticFriction = koopaData.at("kineticFriction").get<float>(),
        .maxVelocity = ReadVector2f(koopaData, "maxVelocity"),
        .shellSpeed = koopaData.at("shellSpeed").get<float>(),
        .baseComboIndex = koopaData.at("baseComboIndex").get<int>(),
        .killImpulse = ReadVector2f(koopaData, "killImpulse"),
        .bumpHopVelocity = ReadVector2f(koopaData, "bumpHopVelocity"),
        .shellWakeUpDelay = koopaData.at("shellWakeUpDelay").get<float>(),
        .shellWakeUpDuration = koopaData.at("shellWakeUpDuration").get<float>(),
        .ledgeLookAhead = koopaData.at("ledgeLookAhead").get<float>(),
        .ledgeRayLength = koopaData.at("ledgeRayLength").get<float>(),
        .flightRange = koopaData.at("flightRange").get<float>(),
        .flightPeriod = koopaData.at("flightPeriod").get<float>(),
        .horizontalFlightRange = koopaData.at("horizontalFlightRange").get<float>(),
        .horizontalFlightPeriod = koopaData.at("horizontalFlightPeriod").get<float>(),
        .flightSwayRange = koopaData.at("flightSwayRange").get<float>(),
        .flightSwayPeriod = koopaData.at("flightSwayPeriod").get<float>(),
        .hopHeight = koopaData.at("hopHeight").get<float>(),
        .hopGravityScale = koopaData.at("hopGravityScale").get<float>(),
        .hopMaxFallSpeed = koopaData.at("hopMaxFallSpeed").get<float>(),
        .shellFrame = koopaData.at("shellFrame").get<int>(),
        .flippedShellFrame = koopaData.at("flippedShellFrame").get<int>(),
        .shellWakeFrameCount = koopaData.at("shellWakeFrameCount").get<int>()
    };

    const JSONLoader::json buzzyBeetleData = LoadDataFile("buzzyBeetle.json");
    m_BuzzyBeetleData = BuzzyBeetleData
    {
        .texture = buzzyBeetleData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(buzzyBeetleData.at("frameSize")),
        .shellFrame = buzzyBeetleData.at("shellFrame").get<int>(),
        .flippedShellFrame = buzzyBeetleData.at("flippedShellFrame").get<int>(),
        .shellWakeFrameCount = buzzyBeetleData.at("shellWakeFrameCount").get<int>()
    };

    const JSONLoader::json piranhaPlantData = LoadDataFile("piranhaPlant.json");
    m_PiranhaPlantData = PiranhaPlantData
    {
        .hitbox = ReadVector2f(piranhaPlantData, "hitbox"),
        .hitboxOffsetY = piranhaPlantData.at("hitboxOffsetY").get<float>(),
        .triggerDistance = piranhaPlantData.at("triggerDistance").get<float>(),
        .riseHeight = piranhaPlantData.at("riseHeight").get<float>(),
        .riseEndTime = piranhaPlantData.at("riseEndTime").get<float>(),
        .lowerStartTime = piranhaPlantData.at("lowerStartTime").get<float>(),
        .lowerEndTime = piranhaPlantData.at("lowerEndTime").get<float>(),
        .attackCooldown = piranhaPlantData.at("attackCooldown").get<float>()
    };

    const JSONLoader::json cheepCheepData = LoadDataFile("cheepCheep.json");
    m_CheepCheepData = CheepCheepData
    {
        .texture = cheepCheepData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(cheepCheepData.at("frameSize")),
        .frameCount = cheepCheepData.at("frameCount").get<int>(),
        .frameTime = cheepCheepData.at("frameTime").get<float>(),
        .hitbox = ReadVector2f(cheepCheepData, "hitbox"),
        .hitboxOffsetY = cheepCheepData.at("hitboxOffsetY").get<float>(),
        .greySpeed = cheepCheepData.at("greySpeed").get<float>(),
        .redSpeed = cheepCheepData.at("redSpeed").get<float>(),
        .bobSpeed = cheepCheepData.at("bobSpeed").get<float>(),
        .bobRange = cheepCheepData.at("bobRange").get<float>(),
        .points = cheepCheepData.at("points").get<int>(),
        .spawnIntervalRange = ReadVector2f(cheepCheepData, "spawnIntervalRange"),
        .maxSpawned = cheepCheepData.at("maxSpawned").get<int>(),
        .spawnOffsetX = cheepCheepData.at("spawnOffsetX").get<float>(),
        .spawnHeights = cheepCheepData.at("spawnHeights").get<std::vector<float>>(),
        .spawnRedChance = cheepCheepData.at("spawnRedChance").get<float>()
    };
    for (const JSONLoader::json& swapData : cheepCheepData.at("greyColourSwaps"))
        m_CheepCheepData.greyColourSwaps.emplace_back(ReadColor(swapData.at(0)), ReadColor(swapData.at(1)));

    const JSONLoader::json blooperData = LoadDataFile("blooper.json");
    m_BlooperData = BlooperData
    {
        .texture = blooperData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(blooperData.at("frameSize")),
        .frameCount = blooperData.at("frameCount").get<int>(),
        .swimFrame = blooperData.at("swimFrame").get<int>(),
        .floatFrame = blooperData.at("floatFrame").get<int>(),
        .hitbox = ReadVector2f(blooperData, "hitbox"),
        .hitboxOffsetY = blooperData.at("hitboxOffsetY").get<float>(),
        .speedStepTime = blooperData.at("speedStepTime").get<float>(),
        .speedPerStep = blooperData.at("speedPerStep").get<float>(),
        .maxSpeedStep = blooperData.at("maxSpeedStep").get<int>(),
        .sinkSpeed = blooperData.at("sinkSpeed").get<float>(),
        .minFloatTime = blooperData.at("minFloatTime").get<float>(),
        .attackHeightAboveFeet = blooperData.at("attackHeightAboveFeet").get<float>(),
        .minTopY = blooperData.at("minTopY").get<float>(),
        .directionChecksPerSecond = blooperData.at("directionChecksPerSecond").get<float>(),
        .hardDirectionChecksPerSecond = blooperData.at("hardDirectionChecksPerSecond").get<float>(),
        .points = blooperData.at("points").get<int>()
    };

    const JSONLoader::json flyingCheepCheepData = LoadDataFile("flyingCheepCheep.json");
    m_FlyingCheepCheepData = FlyingCheepCheepData
    {
        .launchSpeed = flyingCheepCheepData.at("launchSpeed").get<float>(),
        .gravity = flyingCheepCheepData.at("gravity").get<float>(),
        .maxFallSpeed = flyingCheepCheepData.at("maxFallSpeed").get<float>(),
        .horizontalSpeeds = flyingCheepCheepData.at("horizontalSpeeds").get<std::vector<float>>(),
        .walkingSpeedThreshold = flyingCheepCheepData.at("walkingSpeedThreshold").get<float>(),
        .despawnMargin = flyingCheepCheepData.at("despawnMargin").get<float>(),
        .points = flyingCheepCheepData.at("points").get<int>(),
        .stompPoints = flyingCheepCheepData.at("stompPoints").get<int>(),
        .spawnDelays = flyingCheepCheepData.at("spawnDelays").get<std::vector<float>>(),
        .maxSpawned = flyingCheepCheepData.at("maxSpawned").get<int>(),
        .spawnOffsetsX = flyingCheepCheepData.at("spawnOffsetsX").get<std::vector<float>>(),
        .spawnBelowScreen = flyingCheepCheepData.at("spawnBelowScreen").get<float>()
    };

    const JSONLoader::json podobooData = LoadDataFile("podoboo.json");
    m_PodobooData = PodobooData
    {
        .texture = podobooData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(podobooData.at("frameSize")),
        .frameCount = podobooData.at("frameCount").get<int>(),
        .frameTime = podobooData.at("frameTime").get<float>(),
        .hitbox = ReadVector2f(podobooData, "hitbox"),
        .hitboxOffsetY = podobooData.at("hitboxOffsetY").get<float>(),
        .launchSpeedRange = ReadVector2f(podobooData, "launchSpeedRange"),
        .gravity = podobooData.at("gravity").get<float>(),
        .maxFallSpeed = podobooData.at("maxFallSpeed").get<float>(),
        .firstJumpDelay = podobooData.at("firstJumpDelay").get<float>(),
        .jumpIntervals = podobooData.at("jumpIntervals").get<std::vector<float>>(),
        .spawnBelowScreen = podobooData.at("spawnBelowScreen").get<float>()
    };

    const JSONLoader::json hammerBroData = LoadDataFile("hammerBro.json");
    m_HammerBroData = HammerBroData
    {
        .texture = hammerBroData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(hammerBroData.at("frameSize")),
        .walkFrameCount = hammerBroData.at("walkFrameCount").get<int>(),
        .frameTime = hammerBroData.at("frameTime").get<float>(),
        .throwFrame = hammerBroData.at("throwFrame").get<int>(),
        .hitbox = ReadVector2f(hammerBroData, "hitbox"),
        .hitboxOffsetY = hammerBroData.at("hitboxOffsetY").get<float>(),
        .gravity = hammerBroData.at("gravity").get<float>(),
        .maxFallSpeed = hammerBroData.at("maxFallSpeed").get<float>(),
        .highJumpSpeed = hammerBroData.at("highJumpSpeed").get<float>(),
        .lowJumpSpeed = hammerBroData.at("lowJumpSpeed").get<float>(),
        .highJumpMinFeetY = hammerBroData.at("highJumpMinFeetY").get<float>(),
        .lowJumpMaxFeetY = hammerBroData.at("lowJumpMaxFeetY").get<float>(),
        .ignoreLandingTime = hammerBroData.at("ignoreLandingTime").get<float>(),
        .jumpIntervalRange = ReadVector2f(hammerBroData, "jumpIntervalRange"),
        .shimmySpeed = hammerBroData.at("shimmySpeed").get<float>(),
        .shimmyTime = hammerBroData.at("shimmyTime").get<float>(),
        .chaseDelay = hammerBroData.at("chaseDelay").get<float>(),
        .chaseSpeed = hammerBroData.at("chaseSpeed").get<float>(),
        .throwInterval = hammerBroData.at("throwInterval").get<float>(),
        .throwChance = hammerBroData.at("throwChance").get<float>(),
        .holdTime = hammerBroData.at("holdTime").get<float>(),
        .points = hammerBroData.at("points").get<int>(),
        .stompPoints = hammerBroData.at("stompPoints").get<int>(),
        .deathBumpSpeed = hammerBroData.at("deathBumpSpeed").get<float>(),
        .hammerTexture = hammerBroData.at("hammerTexture").get<std::string>(),
        .hammerFrameSize = ReadVector2i(hammerBroData.at("hammerFrameSize")),
        .hammerFrameCount = hammerBroData.at("hammerFrameCount").get<int>(),
        .hammerFrameTime = hammerBroData.at("hammerFrameTime").get<float>(),
        .hammerHoldOffset = ReadVector2f(hammerBroData, "hammerHoldOffset"),
        .hammerSpeed = ReadVector2f(hammerBroData, "hammerSpeed"),
        .hammerGravity = hammerBroData.at("hammerGravity").get<float>(),
        .hammerMaxFallSpeed = hammerBroData.at("hammerMaxFallSpeed").get<float>(),
        .hammerHitbox = ReadVector2f(hammerBroData, "hammerHitbox"),
        .hammerHitboxOffset = ReadVector2f(hammerBroData, "hammerHitboxOffset"),
        .hammerDespawnMargin = hammerBroData.at("hammerDespawnMargin").get<float>()
    };

    const JSONLoader::json spinyData = LoadDataFile("spiny.json");
    m_SpinyData = SpinyData
    {
        .texture = spinyData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(spinyData.at("frameSize")),
        .eggFrame = spinyData.at("eggFrame").get<int>(),
        .walkFrame = spinyData.at("walkFrame").get<int>(),
        .frameCount = spinyData.at("frameCount").get<int>(),
        .frameTime = spinyData.at("frameTime").get<float>(),
        .hitbox = ReadVector2f(spinyData, "hitbox"),
        .mass = spinyData.at("mass").get<float>(),
        .staticFriction = spinyData.at("staticFriction").get<float>(),
        .kineticFriction = spinyData.at("kineticFriction").get<float>(),
        .maxVelocity = ReadVector2f(spinyData, "maxVelocity"),
        .eggLaunchSpeed = spinyData.at("eggLaunchSpeed").get<float>(),
        .eggGravity = spinyData.at("eggGravity").get<float>(),
        .eggMaxFallSpeed = spinyData.at("eggMaxFallSpeed").get<float>(),
        .walkRightChance = spinyData.at("walkRightChance").get<float>(),
        .bumpImpulse = ReadVector2f(spinyData, "bumpImpulse"),
        .points = spinyData.at("points").get<int>()
    };

    const JSONLoader::json lakituData = LoadDataFile("lakitu.json");
    m_LakituData = LakituData
    {
        .texture = lakituData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(lakituData.at("frameSize")),
        .normalFrame = lakituData.at("normalFrame").get<int>(),
        .duckFrame = lakituData.at("duckFrame").get<int>(),
        .duckTime = lakituData.at("duckTime").get<float>(),
        .hitbox = ReadVector2f(lakituData, "hitbox"),
        .hitboxOffsetY = lakituData.at("hitboxOffsetY").get<float>(),
        .baseSpeeds = lakituData.at("baseSpeeds").get<std::vector<float>>(),
        .speedStep = lakituData.at("speedStep").get<float>(),
        .distanceStep = lakituData.at("distanceStep").get<float>(),
        .maxDistance = lakituData.at("maxDistance").get<float>(),
        .turnDeceleration = lakituData.at("turnDeceleration").get<float>(),
        .runningSpeedThreshold = lakituData.at("runningSpeedThreshold").get<float>(),
        .fastScrollSpeed = lakituData.at("fastScrollSpeed").get<float>(),
        .catchUpSpeedMultiplier = lakituData.at("catchUpSpeedMultiplier").get<float>(),
        .scrollSampleTimeout = lakituData.at("scrollSampleTimeout").get<float>(),
        .fleeSpeed = lakituData.at("fleeSpeed").get<float>(),
        .throwInterval = lakituData.at("throwInterval").get<float>(),
        .throwMinPlayerBottom = lakituData.at("throwMinPlayerBottom").get<float>(),
        .eggOffsetY = lakituData.at("eggOffsetY").get<float>(),
        .maxSpinies = lakituData.at("maxSpinies").get<int>(),
        .respawnDelay = lakituData.at("respawnDelay").get<float>(),
        .respawnOffsetX = lakituData.at("respawnOffsetX").get<float>(),
        .respawnTop = lakituData.at("respawnTop").get<float>(),
        .despawnMargin = lakituData.at("despawnMargin").get<float>(),
        .deathGravity = lakituData.at("deathGravity").get<float>(),
        .deathMaxFallSpeed = lakituData.at("deathMaxFallSpeed").get<float>(),
        .deathBumpSpeed = lakituData.at("deathBumpSpeed").get<float>(),
        .points = lakituData.at("points").get<int>(),
        .stompPoints = lakituData.at("stompPoints").get<int>()
    };

    const JSONLoader::json bulletBillData = LoadDataFile("bulletBill.json");
    m_BulletBillData = BulletBillData
    {
        .texture = bulletBillData.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(bulletBillData.at("frameSize")),
        .hitbox = ReadVector2f(bulletBillData, "hitbox"),
        .hitboxOffsetY = bulletBillData.at("hitboxOffsetY").get<float>(),
        .speed = bulletBillData.at("speed").get<float>(),
        .gravity = bulletBillData.at("gravity").get<float>(),
        .maxFallSpeed = bulletBillData.at("maxFallSpeed").get<float>(),
        .despawnMargin = bulletBillData.at("despawnMargin").get<float>(),
        .points = bulletBillData.at("points").get<int>(),
        .stompPoints = bulletBillData.at("stompPoints").get<int>(),
        .fireSound = bulletBillData.at("fireSound").get<std::string>(),
        .maxBullets = bulletBillData.at("maxBullets").get<int>(),
        .cannonTickSlots = bulletBillData.at("cannonTickSlots").get<int>(),
        .frenzyMaxBullets = bulletBillData.at("frenzyMaxBullets").get<int>(),
        .frenzySpawnDelay = bulletBillData.at("frenzySpawnDelay").get<float>(),
        .frenzySpawnOffsetX = bulletBillData.at("frenzySpawnOffsetX").get<float>(),
        .frenzyHeights = bulletBillData.at("frenzyHeights").get<std::vector<float>>(),
        .cannonFrameTime = bulletBillData.at("cannonFrameTime").get<float>(),
        .cannonPickChance = bulletBillData.at("cannonPickChance").get<float>(),
        .hardCannonPickChance = bulletBillData.at("hardCannonPickChance").get<float>(),
        .cannonTimerReset = bulletBillData.at("cannonTimerReset").get<int>(),
        .playerTooCloseDistance = bulletBillData.at("playerTooCloseDistance").get<float>()
    };
}

void superMarioBros::GameData::LoadPowerUpData()
{
    const JSONLoader::json powerUpData = LoadDataFile("powerUp.json");
    m_PowerUpData = PowerUpData
    {
        .walkSpeed = powerUpData.at("walkSpeed").get<float>(),
        .pointsTextOffset = powerUpData.at("pointsTextOffset").get<float>(),
        .hitbox = ReadVector2f(powerUpData, "hitbox")
    };

    const JSONLoader::json mushroomData = LoadDataFile("mushroom.json");
    m_MushroomData = MushroomData
    {
        .bumpImpulse = ReadVector2f(mushroomData, "bumpImpulse"),
        .mass = mushroomData.at("mass").get<float>(),
        .staticFriction = mushroomData.at("staticFriction").get<float>()
    };

    const JSONLoader::json starData = LoadDataFile("star.json");
    m_StarData = StarData
    {
        .restitution = starData.at("restitution").get<float>(),
        .maxVelocity = ReadVector2f(starData, "maxVelocity"),
        .horizontalSpeed = starData.at("horizontalSpeed").get<float>(),
        .bounceSpeed = starData.at("bounceSpeed").get<float>()
    };

    const JSONLoader::json fireBallData = LoadDataFile("fireBall.json");
    m_FireBallData = FireBallData
    {
        .launchImpulse = ReadVector2f(fireBallData, "launchImpulse"),
        .restitution = fireBallData.at("restitution").get<float>(),
        .mass = fireBallData.at("mass").get<float>(),
        .maxVelocity = ReadVector2f(fireBallData, "maxVelocity")
    };
}

void superMarioBros::GameData::LoadBlockData()
{
    const JSONLoader::json data = LoadDataFile("block.json");

    m_BlockData = BlockData
    {
        .multiCoinCount = data.at("multiCoinCount").get<int>(),
        .debrisOffset = data.at("debrisOffset").get<float>(),
        .bumpAreaHalfWidth = data.at("bumpAreaHalfWidth").get<float>(),
        .bumpAreaHeight = data.at("bumpAreaHeight").get<float>()
    };
}

void superMarioBros::GameData::LoadCastleData()
{
    const JSONLoader::json data = LoadDataFile("castle.json");

    const auto readCastle = [](const JSONLoader::json& castleData)
    {
        return CastleData{ .texture = castleData.at("texture").get<std::string>(), .flagOffset = ReadVector2f(castleData, "flagOffset") };
    };

    m_SmallCastleData = readCastle(data.at("small"));
    m_BigCastleData = readCastle(data.at("big"));
}

void superMarioBros::GameData::LoadVineData()
{
    const JSONLoader::json data = LoadDataFile("vine.json");

    m_VineData = VineData
    {
        .texture = data.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(data.at("frameSize")),
        .renderLayer = data.at("renderLayer").get<int>(),
        .growSpeed = data.at("growSpeed").get<float>(),
        .growSound = data.at("growSound").get<std::string>(),
        .colliderWidth = data.at("colliderWidth").get<float>(),
        .climbSpeed = data.at("climbSpeed").get<float>(),
        .climbOffsetX = data.at("climbOffsetX").get<float>(),
        .regrabDelay = data.at("regrabDelay").get<float>()
    };
}

void superMarioBros::GameData::LoadAirBubbleData()
{
    const JSONLoader::json data = LoadDataFile("airBubble.json");

    m_AirBubbleData = AirBubbleData
    {
        .texture = data.at("texture").get<std::string>(),
        .maxBubbles = data.at("maxBubbles").get<int>(),
        .spawnDelays = data.at("spawnDelays").get<std::vector<float>>(),
        .riseSpeeds = data.at("riseSpeeds").get<std::vector<float>>(),
        .spawnOffset = ReadVector2f(data, "spawnOffset"),
        .removeY = data.at("removeY").get<float>()
    };
}

void superMarioBros::GameData::LoadSpringboardData()
{
    const JSONLoader::json data = LoadDataFile("springboard.json");

    m_SpringboardData = SpringboardData
    {
        .texture = data.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(data.at("frameSize")),
        .stepDuration = data.at("stepDuration").get<float>(),
        .stepOffsets = data.at("stepOffsets").get<std::vector<float>>(),
        .stepFrames = data.at("stepFrames").get<std::vector<int>>(),
        .superJumpFirstStep = data.at("superJumpFirstStep").get<int>(),
        .bounceHeight = data.at("bounceHeight").get<float>(),
        .superBounceHeight = data.at("superBounceHeight").get<float>(),
        .exitHorizontalSpeedScale = data.at("exitHorizontalSpeedScale").get<float>(),
        .exitMinHorizontalSpeed = data.at("exitMinHorizontalSpeed").get<float>()
    };

    if (m_SpringboardData.stepOffsets.empty() || m_SpringboardData.stepOffsets.size() != m_SpringboardData.stepFrames.size())
        throw std::runtime_error("springboard.json needs the same number of stepOffsets and stepFrames, and at least one step.");
}

void superMarioBros::GameData::LoadBowserData()
{
    const JSONLoader::json data = LoadDataFile("bowser.json");

    m_BowserData = BowserData
    {
        .texture = data.at("texture").get<std::string>(),
        .frameSize = ReadVector2i(data.at("frameSize")),
        .frameDuration = data.at("frameDuration").get<float>(),
        .hitbox = ReadVector2f(data, "hitbox"),
        .headRaise = data.at("headRaise").get<float>(),
        .mass = data.at("mass").get<float>(),
        .activationDistance = data.at("activationDistance").get<int>(),
        .walkSpeed = data.at("walkSpeed").get<float>(),
        .patrolRanges = data.at("patrolRanges").get<std::vector<float>>(),
        .jumpIntervals = data.at("jumpIntervals").get<std::vector<float>>(),
        .jumpHeight = data.at("jumpHeight").get<float>(),
        .gravityScale = data.at("gravityScale").get<float>(),
        .firstBreathDelay = data.at("firstBreathDelay").get<float>(),
        .breathDelays = data.at("breathDelays").get<std::vector<float>>(),
        .hardBreathDelays = data.at("hardBreathDelays").get<std::vector<float>>(),
        .mouthOpenTime = data.at("mouthOpenTime").get<float>(),
        .fireTexture = data.at("fireTexture").get<std::string>(),
        .fireFrameSize = ReadVector2i(data.at("fireFrameSize")),
        .fireFrameCount = data.at("fireFrameCount").get<int>(),
        .fireFrameDuration = data.at("fireFrameDuration").get<float>(),
        .fireHitbox = ReadVector2f(data, "fireHitbox"),
        .fireHitboxOffset = ReadVector2f(data, "fireHitboxOffset"),
        .fireSpeed = data.at("fireSpeed").get<float>(),
        .hardFireSpeed = data.at("hardFireSpeed").get<float>(),
        .fireVerticalSpeed = data.at("fireVerticalSpeed").get<float>(),
        .fireSpawnOffset = ReadVector2f(data, "fireSpawnOffset"),
        .fireHeights = data.at("fireHeights").get<std::vector<float>>(),
        .offscreenFireMargin = data.at("offscreenFireMargin").get<float>(),
        .frenzyDelays = data.at("frenzyDelays").get<std::vector<float>>(),
        .hardFrenzyDelays = data.at("hardFrenzyDelays").get<std::vector<float>>(),
        .frenzyFireHeights = data.at("frenzyFireHeights").get<std::vector<float>>(),
        .hammerThrowInterval = data.at("hammerThrowInterval").get<float>(),
        .hammerThrowChance = data.at("hammerThrowChance").get<float>(),
        .maxHammers = data.at("maxHammers").get<int>(),
        .hammerHoldOffset = ReadVector2f(data, "hammerHoldOffset"),
        .fireSound = data.at("fireSound").get<std::string>(),
        .hitSound = data.at("hitSound").get<std::string>(),
        .hitsToKill = data.at("hitsToKill").get<int>(),
        .killPoints = data.at("killPoints").get<int>(),
        .defaultDisguise = data.at("defaultDisguise").get<std::string>(),
        .deathImpulse = ReadVector2f(data, "deathImpulse")
    };

    for (const auto& [disguiseName, disguiseData] : data.at("disguises").items())
    {
        BowserDisguise& disguise = m_BowserData.disguises[disguiseName];
        disguise = BowserDisguise{ .texture = disguiseData.at("texture").get<std::string>(), .frameSize = ReadVector2i(disguiseData.at("frameSize")), .frame = ReadVector2i(disguiseData.at("frame")) };
        if (disguiseData.contains("theme"))
            disguise.theme = LevelData::StringToAreaTheme(disguiseData.at("theme").get<std::string>());
    }

    if (m_BowserData.disguises.contains(m_BowserData.defaultDisguise) == false)
        throw std::runtime_error("bowser.json defaultDisguise " + m_BowserData.defaultDisguise + " is not in disguises.");
}

const superMarioBros::BowserDisguise& superMarioBros::GameData::GetBowserDisguise(const std::string& disguiseName) const
{
    const std::string& name = disguiseName.empty() ? m_BowserData.defaultDisguise : disguiseName;
    const auto it = m_BowserData.disguises.find(name);
    if (it == m_BowserData.disguises.end())
        throw std::runtime_error("No Bowser disguise named " + name + " in bowser.json.");

    return it->second;
}

void superMarioBros::GameData::LoadCastleEndingData()
{
    const JSONLoader::json data = LoadDataFile("castleEnding.json");

    m_CastleEndingData = CastleEndingData
    {
        .bridgeTexture = data.at("bridgeTexture").get<std::string>(),
        .chainTexture = data.at("chainTexture").get<std::string>(),
        .axeTexture = data.at("axeTexture").get<std::string>(),
        .axeFrameCount = data.at("axeFrameCount").get<int>(),
        .axeFrameDuration = data.at("axeFrameDuration").get<float>(),
        .axeHitbox = ReadVector2f(data, "axeHitbox"),
        .toadTexture = data.at("toadTexture").get<std::string>(),
        .princessTexture = data.at("princessTexture").get<std::string>(),
        .collapseInterval = data.at("collapseInterval").get<float>(),
        .collapseSound = data.at("collapseSound").get<std::string>(),
        .collapseEndDelay = data.at("collapseEndDelay").get<float>(),
        .bowserFallSound = data.at("bowserFallSound").get<std::string>(),
        .worldClearSound = data.at("worldClearSound").get<std::string>(),
        .toadStopDistance = data.at("toadStopDistance").get<float>(),
        .cameraLockTilesPastAxe = data.at("cameraLockTilesPastAxe").get<int>(),
        .cameraPanSpeed = data.at("cameraPanSpeed").get<float>(),
        .firstLine = data.at("firstLine").get<std::string>(),
        .secondLine = data.at("secondLine").get<std::string>(),
        .princessSecondLine = data.at("princessSecondLine").get<std::string>(),
        .firstLineOffset = ReadVector2f(data, "firstLineOffset"),
        .secondLineOffset = ReadVector2f(data, "secondLineOffset"),
        .textSize = data.at("textSize").get<int>(),
        .secondLineDelay = data.at("secondLineDelay").get<float>(),
        .finishDelay = data.at("finishDelay").get<float>()
    };
}

void superMarioBros::GameData::LoadBackgroundData()
{
    const JSONLoader::json data = LoadDataFile("backgrounds.json");

    m_Backgrounds.clear();
    for (const auto& [background, backgroundData] : data.items())
    {
        m_Backgrounds[background] = BackgroundData
        {
            .texture = backgroundData.value("texture", background),
            .clearColor = ReadColor(backgroundData, "clearColor"),
            .offsetY = backgroundData.at("offsetY").get<float>(),
            .hasTexture = backgroundData.at("hasTexture").get<bool>(),
            .music = backgroundData.at("music").get<std::string>()
        };
    }
}

void superMarioBros::GameData::LoadFireBarData()
{
    const JSONLoader::json data = LoadDataFile("fireBar.json");

    m_FireBarData = FireBarData
    {
        .spritePath = data.at("spritePath").get<std::string>(),
        .frameSize = ReadVector2i(data.at("frameSize")),
        .frameCount = data.at("frameCount").get<int>(),
        .frameDuration = data.at("frameDuration").get<float>(),
        .segmentCount = data.at("segmentCount").get<int>(),
        .longSegmentCount = data.at("longSegmentCount").get<int>(),
        .segmentSpacing = data.at("segmentSpacing").get<float>(),
        .hitboxSize = data.at("hitboxSize").get<float>(),
        .normalRevolutionTime = data.at("normalRevolutionTime").get<float>(),
        .fastRevolutionTime = data.at("fastRevolutionTime").get<float>(),
        .startAngle = data.at("startAngle").get<float>()
    };
}

void superMarioBros::GameData::LoadPlatformData()
{
    const JSONLoader::json data = LoadDataFile("platform.json");

    m_PlatformData = PlatformData
    {
        .spritePath = data.at("spritePath").get<std::string>(),
        .height = data.at("height").get<float>(),
        .speed = data.at("speed").get<float>(),
        .rangePeakSpeed = data.at("rangePeakSpeed").get<float>(),
        .riderStartSpeed = data.at("riderStartSpeed").get<float>(),
        .riderDetectionTolerance = data.at("riderDetectionTolerance").get<float>(),
        .ropeTexture = data.at("ropeTexture").get<std::string>(),
        .ropeRenderLayer = data.at("ropeRenderLayer").get<int>(),
        .dropAcceleration = data.at("dropAcceleration").get<float>(),
        .dropMaxSpeed = data.at("dropMaxSpeed").get<float>(),
        .balanceAcceleration = data.at("balanceAcceleration").get<float>(),
        .balanceMaxSpeed = data.at("balanceMaxSpeed").get<float>(),
        .balanceFallAcceleration = data.at("balanceFallAcceleration").get<float>(),
        .balanceTopLimit = data.at("balanceTopLimit").get<float>(),
        .balanceRopeTop = data.at("balanceRopeTop").get<float>(),
        .hardModeBalanceOffsetX = data.at("hardModeBalanceOffsetX").get<float>(),
        .balanceBreakPoints = data.at("balanceBreakPoints").get<int>()
    };
}

void superMarioBros::GameData::LoadHudData()
{
    const JSONLoader::json data = LoadDataFile("hud.json");

    m_HudData = HudData
    {
        .pointsRiseSpeed = data.at("pointsRiseSpeed").get<float>(),
        .timerTickTime = data.at("timerTickTime").get<float>(),
        .warpZoneText = data.at("warpZoneText").get<std::string>(),
        .warpZoneTextSize = data.at("warpZoneTextSize").get<unsigned int>(),
        .warpZoneTextRowsAbovePipe = data.at("warpZoneTextRowsAbovePipe").get<int>(),
        .mainMenuGameText = data.at("mainMenuGameText").get<std::string>(),
        .mainMenuEditorText = data.at("mainMenuEditorText").get<std::string>(),
        .mainMenuFirstOptionViewportY = data.at("mainMenuFirstOptionViewportY").get<float>(),
        .mainMenuOptionSpacingViewportY = data.at("mainMenuOptionSpacingViewportY").get<float>(),
        .mainMenuCursorTexture = data.at("mainMenuCursorTexture").get<std::string>(),
        .mainMenuCursorScale = data.at("mainMenuCursorScale").get<float>(),
        .mainMenuCursorGap = data.at("mainMenuCursorGap").get<float>(),
        .pauseMenuContinueText = data.at("pauseMenuContinueText").get<std::string>(),
        .pauseMenuReturnText = data.at("pauseMenuReturnText").get<std::string>(),
        .pauseMenuFirstOptionViewportY = data.at("pauseMenuFirstOptionViewportY").get<float>(),
        .pauseMenuOptionSpacingViewportY = data.at("pauseMenuOptionSpacingViewportY").get<float>(),
        .panelFillColor = ReadColor(data, "panelFillColor"),
        .panelOutlineColor = ReadColor(data, "panelOutlineColor"),
        .panelOutlineThickness = data.at("panelOutlineThickness").get<float>(),
        .panelPaddingRatio = data.at("panelPaddingRatio").get<float>(),
        .panelCanvasRenderLayer = data.at("panelCanvasRenderLayer").get<int>()
    };
    m_HudData.panelFillColor.a = data.at("panelFillAlpha").get<std::uint8_t>();
}

void superMarioBros::GameData::LoadEditorData()
{
    const JSONLoader::json data = LoadDataFile("editor.json");

    m_EditorData = EditorData
    {
        .loadMenuItemSpacing = data.at("loadMenuItemSpacing").get<int>(),
        .loadMenuInitialSpacing = data.at("loadMenuInitialSpacing").get<int>(),
        .menuSelectorSpacing = data.at("menuSelectorSpacing").get<int>(),
        .menuRowSpacing = data.at("menuRowSpacing").get<float>(),
        .errorMessageDuration = data.at("errorMessageDuration").get<float>(),
        .saveMenuItemSpacing = data.at("saveMenuItemSpacing").get<float>(),
        .keyboardKeySize = ReadVector2f(data, "keyboardKeySize"),
        .keyboardKeySpacing = ReadVector2f(data, "keyboardKeySpacing"),
        .keyboardStartPosition = ReadVector2f(data, "keyboardStartPosition"),
        .keyboardKeyTextSize = data.at("keyboardKeyTextSize").get<unsigned int>(),
        .keyboardSpecialKeyTextSize = data.at("keyboardSpecialKeyTextSize").get<unsigned int>(),
        .markerRenderLayer = data.at("markerRenderLayer").get<int>(),
        .selectorInitialMoveDelay = data.at("selectorInitialMoveDelay").get<float>(),
        .selectorRepeatMoveDelay = data.at("selectorRepeatMoveDelay").get<float>(),
        .exitAreaMap = data.at("exitAreaMap").get<std::string>(),
        .refusalTextSize = data.at("refusalTextSize").get<unsigned int>(),
        .refusalTextViewportY = data.at("refusalTextViewportY").get<float>(),
        .repeatZoneTextSize = data.at("repeatZoneTextSize").get<unsigned int>(),
        .repeatZoneTextRowsAbove = data.at("repeatZoneTextRowsAbove").get<int>(),
        .repeatZoneLabelRow = data.at("repeatZoneLabelRow").get<int>(),
        .repeatZoneHintDuration = data.at("repeatZoneHintDuration").get<float>(),
        .repeatZoneFromText = data.at("repeatZoneFromText").get<std::string>(),
        .repeatZoneToText = data.at("repeatZoneToText").get<std::string>(),
        .repeatZonePathText = data.at("repeatZonePathText").get<std::string>(),
        .cameraUnlockedIcon = data.at("cameraUnlockedIcon").get<std::string>(),
        .cameraLockedIcon = data.at("cameraLockedIcon").get<std::string>(),
        .hardModeOffIcon = data.at("hardModeOffIcon").get<std::string>(),
        .hardModeOnIcon = data.at("hardModeOnIcon").get<std::string>(),
        .coverEverythingIcon = data.at("coverEverythingIcon").get<std::string>(),
        .coverBackgroundIcon = data.at("coverBackgroundIcon").get<std::string>(),
        .coverModeBadgeSheet = data.at("coverModeBadgeSheet").get<std::string>(),
        .exitIcon = data.at("exitIcon").get<std::string>(),
        .exitConfirmText = data.at("exitConfirmText").get<std::string>(),
        .loadMenuMaxVisibleItems = data.at("loadMenuMaxVisibleItems").get<int>(),
        .loadMenuMoreItemsText = data.at("loadMenuMoreItemsText").get<std::string>(),
        .menuInitialScrollDelay = data.at("menuInitialScrollDelay").get<float>(),
        .menuRepeatScrollDelay = data.at("menuRepeatScrollDelay").get<float>(),
        .levelNameMaxLength = data.at("levelNameMaxLength").get<int>(),
        .levelFileMaxBytes = data.at("levelFileMaxBytes").get<int>(),
        .levelFileMaxColumns = data.at("levelFileMaxColumns").get<int>(),
        .levelFileMaxMaps = data.at("levelFileMaxMaps").get<int>(),
        .levelServerUrl = data.at("levelServerUrl").get<std::string>()
    };
}

void superMarioBros::GameData::LoadTileData()
{
    const JSONLoader::json data = LoadDataFile("tiles.json");
    const sf::Vector2i invisibleBackgroundCell = ReadVector2i(data.at("invisibleBackgroundCell"));

    m_Tiles.clear();
    for (const JSONLoader::json& tileData : data.at("tiles"))
    {
        const int id = tileData.at("id").get<int>();
        if (id < 0 || id >= tileIds::NONE)
            throw std::runtime_error("Tile id '" + std::to_string(id) + "' in tiles.json must be between 0 and " + std::to_string(tileIds::NONE - 1) + ".");

        TileInfo tile
        {
            .id = static_cast<TileId>(id),
            .name = tileData.at("name").get<std::string>(),
            .builder = ReadEnum(tileData, "builder", TILE_BUILDER_NAMES, std::nullopt),
            .variant = ReadEnum(tileData, "variant", TILE_VARIANT_NAMES, TileVariant::Normal),
            .item = ReadEnum(tileData, "item", BLOCK_ITEM_NAMES, BlockItem::None),
            .toolItem = ReadEnum(tileData, "toolItem", BLOCK_ITEM_NAMES, BlockItem::None),
            .acceptsItemTools = tileData.value("acceptsItemTools", false),
            .hasHalfTileOffset = tileData.value("hasHalfTileOffset", false),
            .isFlying = tileData.value("isFlying", false),
            .isFlyingHorizontally = tileData.value("isFlyingHorizontally", false),
            .waitsForRider = tileData.value("waitsForRider", false),
            .drawsRope = tileData.value("drawsRope", false),
            .isStopMarker = tileData.value("isStopMarker", false),
            .isCover = tileData.value("isCover", false),
            .frenzy = ReadEnum(tileData, "frenzy", ENEMY_FRENZY_NAMES, EnemyFrenzy::None),
            .platformBehaviour = ReadEnum(tileData, "platformBehaviour", PLATFORM_BEHAVIOUR_NAMES, PlatformBehaviour::Moving),
            .platformSkin = tileData.value("platformSkin", 0),
            .platformFrameRow = tileData.value("platformFrameRow", 0),
            .platformWidth = tileData.value("platformWidth", 0.0f),
            .backgroundCell = tileData.contains("backgroundCell") ? ReadVector2i(tileData.at("backgroundCell")) : invisibleBackgroundCell,
            .paletteSheet = ReadEnum(tileData, "paletteSheet", PALETTE_SHEET_NAMES, PaletteSheet::Tiles)
        };

        if (tileData.contains("paletteCells"))
        {
            for (const JSONLoader::json& cell : tileData.at("paletteCells"))
                tile.paletteCells.push_back(ReadVector2i(cell));
        }

        if (tileData.contains("editorOverlayCells"))
        {
            for (const auto& cell : tileData.at("editorOverlayCells"))
                tile.editorOverlayCells.push_back(ReadVector2i(cell));
        }

        if (tileData.contains("rowEdgeCells"))
        {
            const JSONLoader::json& edgeCells = tileData.at("rowEdgeCells");
            tile.rowEdgeCells = RowEdgeCells{ .left = ReadVector2i(edgeCells.at("left")), .middle = ReadVector2i(edgeCells.at("middle")), .right = ReadVector2i(edgeCells.at("right")) };
        }

        if (tileData.contains("fillBelowCell"))
            tile.fillBelowCell = ReadVector2i(tileData.at("fillBelowCell"));

        if (tileData.contains("topCell"))
        {
            tile.topCell = ReadVector2i(tileData.at("topCell"));
            tile.topCellBelow = tileData.at("topCellBelow").get<TileId>();
        }

        if (m_Tiles.emplace(tile.id, std::move(tile)).second == false)
            throw std::runtime_error("Duplicate tile id '" + std::to_string(id) + "' in tiles.json.");
    }

    for (const TileId requiredId : { tileIds::EMPTY, tileIds::PIPE_TOP_LEFT, tileIds::PIPE_TOP_RIGHT, tileIds::PIPE_MIDDLE_LEFT, tileIds::PIPE_MIDDLE_RIGHT, tileIds::SIDE_PIPE_TOP_RIGHT, tileIds::SIDE_PIPE_TOP_LEFT, tileIds::PIRANHA_PLANT, tileIds::CHECK_POINT, tileIds::PLATFORM })
        (void)GetTileInfo(requiredId);
}

void superMarioBros::GameData::LoadPaletteData()
{
    const JSONLoader::json data = LoadDataFile("palettes.json");
    const JSONLoader::json& palettes = data.at("palettes");

    m_TextureColourSwaps.clear();
    for (const auto& [texturePath, paletteName] : data.at("textures").items())
    {
        std::unordered_map<AreaTheme, ColourSwaps>& themeSwaps = m_TextureColourSwaps[texturePath];
        for (const auto& [themeName, swapsData] : palettes.at(paletteName.get<std::string>()).items())
        {
            ColourSwaps& colourSwaps = themeSwaps[LevelData::StringToAreaTheme(themeName)];
            for (const JSONLoader::json& swapData : swapsData)
                colourSwaps.emplace_back(ReadColor(swapData.at(0)), ReadColor(swapData.at(1)));
        }
    }

    m_TextureFrameRows.clear();
    for (const auto& [texturePath, themeRows] : data.at("frameRows").items())
    {
        for (const auto& [themeName, row] : themeRows.items())
            m_TextureFrameRows[texturePath][LevelData::StringToAreaTheme(themeName)] = row.get<int>();
    }

    m_TextureCellColourSwaps.clear();
    for (const auto& [texturePath, paletteCells] : data.at("regions").items())
    {
        for (const auto& [paletteName, cells] : paletteCells.items())
        {
            for (const auto& [themeName, swapsData] : palettes.at(paletteName).items())
            {
                ColourSwaps colourSwaps;
                for (const JSONLoader::json& swapData : swapsData)
                    colourSwaps.emplace_back(ReadColor(swapData.at(0)), ReadColor(swapData.at(1)));

                CellColourSwaps& cellSwaps = m_TextureCellColourSwaps[texturePath][LevelData::StringToAreaTheme(themeName)];
                for (const JSONLoader::json& cell : cells)
                    cellSwaps.emplace_back(ReadVector2i(cell), colourSwaps);
            }
        }
    }

    m_TextureCellCopies.clear();
    for (const auto& [texturePath, themeCopies] : data.at("cellCopies").items())
    {
        for (const auto& [themeName, copies] : themeCopies.items())
        {
            std::vector<CellCopy>& cellCopies = m_TextureCellCopies[texturePath][LevelData::StringToAreaTheme(themeName)];
            for (const JSONLoader::json& copyData : copies)
                cellCopies.push_back(CellCopy{ .cell = ReadVector2i(copyData.at("cell")), .sourceTexture = copyData.at("from").get<std::string>(), .sourceCell = ReadVector2i(copyData.at("fromCell")) });
        }
    }
}

void superMarioBros::GameData::LoadMusicData()
{
    const JSONLoader::json data = LoadDataFile("music.json");

    m_ThemeMusic.clear();
    for (const auto& [themeName, musicPath] : data.at("themeMusic").items())
        m_ThemeMusic[LevelData::StringToAreaTheme(themeName)] = musicPath.get<std::string>();

    m_AutomaticMusicName = data.at("automaticTrackName").get<std::string>();
    m_MusicTracks.clear();
    for (const JSONLoader::json& trackData : data.at("tracks"))
        m_MusicTracks.push_back(MusicTrack{ .name = trackData.at("name").get<std::string>(), .file = trackData.at("file").get<std::string>() });

    m_MusicLoops.clear();
    for (const JSONLoader::json& loopData : data.at("loops"))
    {
        m_MusicLoops.push_back(MusicLoop
        {
            .file = loopData.at("file").get<std::string>(),
            .startSample = loopData.at("startSample").get<std::uint64_t>(),
            .lengthSample = loopData.at("lengthSample").get<std::uint64_t>()
        });
    }
}

diji::PanelStyle superMarioBros::GameData::GetPanelStyle() const
{
    return diji::PanelStyle
    {
        .fillColor = m_HudData.panelFillColor,
        .outlineColor = m_HudData.panelOutlineColor,
        .outlineThickness = m_HudData.panelOutlineThickness,
        .paddingRatio = m_HudData.panelPaddingRatio
    };
}
