#pragma once
#include "Engine/Singleton/Singleton.h"
#include "../Helpers/LevelData.h"

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    struct PanelStyle;
}

namespace superMarioBros
{
    static const std::string DATA_PATH = "../SuperMarioBros/Resources/data/";

    enum class TileBuilder : std::uint8_t
    {
        None,
        Ground,
        Foreground,
        Brick,
        HiddenBlock,
        LuckyBlock,
        UsedBlock,
        Bridge,
        BridgeChain,
        Axe,
        Toad,
        Princess,
        Bowser,
        Springboard,
        Goomba,
        Koopa,
        PiranhaPlant,
        CheepCheep,
        CheepCheepSpawner,
        BowserFlameSpawner,
        Blooper,
        Podoboo,
        HammerBro,
        Spiny,
        Lakitu,
        BulletBillCannon,
        FlagPole,
        Castle,
        StaticCoin,
        CheckPoint,
        Platform,
        EditorTool
    };

    enum class TileVariant : std::uint8_t
    {
        Normal,
        Red,
        Big,
        BuzzyBeetle
    };

    enum class BlockItem : std::uint8_t
    {
        None,
        Coin,
        MultiCoin,
        PowerUp,
        Star,
        OneUp,
        Vine
    };

    enum class PlatformBehaviour : std::uint8_t
    {
        Moving,
        Drop,
        Balance
    };

    enum class PaletteSheet : std::uint8_t
    {
        Tiles,
        Enemies
    };

    struct RowEdgeCells
    {
        sf::Vector2i left;
        sf::Vector2i middle;
        sf::Vector2i right;
    };

    struct TileInfo
    {
        TileId id{};
        std::string name;
        TileBuilder builder{};
        TileVariant variant{};
        BlockItem item{};
        BlockItem toolItem{};
        bool acceptsItemTools{};
        bool hasHalfTileOffset{};
        bool isFlying{};
        bool isFlyingHorizontally{};
        bool waitsForRider{};
        bool drawsRope{};
        bool isStopMarker{};
        bool isCover{};
        EnemyFrenzy frenzy{};
        PlatformBehaviour platformBehaviour{};
        int platformSkin{};
        int platformFrameRow{};
        float platformWidth{};
        sf::Vector2i backgroundCell{};
        PaletteSheet paletteSheet{};
        std::vector<sf::Vector2i> paletteCells;
        std::vector<sf::Vector2i> editorOverlayCells;
        std::optional<RowEdgeCells> rowEdgeCells;
        std::optional<sf::Vector2i> fillBelowCell;
        std::optional<sf::Vector2i> topCell;
        TileId topCellBelow{};
    };

    struct WorldData
    {
        float tileSize{};
        int maxLevelHeight{};
        float nesPixelsPerTile{};
        sf::Vector2f arenaSize{};
        float arenaTopOffset{};
        sf::Vector2f gravity{};
        sf::Color skyColor{};
        int bonusAreaColumnOffset{};
        int bonusAreaGapColumns{};
        int enemyActivationDistance{};
        float objectActivationDistance{};
        int coinRenderLayer{};
        int enemyRenderLayer{};
        int playerRenderLayer{};
        int fireBarRenderLayer{};
        float killPlaneY{};
        float vineAreaKillPlaneY{};
        float waterKillPlaneY{};
        int firstPlayerMilestone{};
        int backgroundBottomRow{};
        sf::Vector2f fireworksSpawnArea{};
        int castleWallTopRow{};
        int castleWallBottomRow{};
        sf::Vector2i castleWallTopCell{};
        sf::Vector2i castleWallBrickCell{};
        float nesPixelSize{};
        sf::FloatRect arenaBounds{};
    };

    struct SwimData
    {
        float strokeSpeed{};
        float riseGravity{};
        float fallGravity{};
        float surfaceGravity{};
        float maxFallSpeed{};
        float maxSpeedX{};
        float groundMaxSpeedX{};
        float surfaceY{};
        float controlCutoffY{};
        float strokeDuration{};
        float armFastFrameTime{};
        float armSlowFrameTime{};
        float armFastSpeedThreshold{};
        float kickFrameTime{};
        std::string strokeSound;
        float headBumpSpeed{};
        std::string headBumpSound;
        float currentEdgeMargin{};
        float currentPullSpeed{};
        float currentDownForce{};
        float currentMaxFallSpeed{};
        float currentStrokeSpeed{};
        float currentRiseGravity{};
        float currentFallGravity{};
    };

    struct PlayerData
    {
        float spriteFrameTime{};
        float spriteScale{};
        float width{};
        float height{};
        float bigHeight{};
        float mass{};
        float staticFriction{};
        float kineticFriction{};
        sf::Vector2f colliderMaxVelocity{};
        sf::Vector2f baseMaxVelocity{};
        sf::Vector2f sprintMaxVelocity{};
        float baseAcceleration{};
        float sprintAcceleration{};
        float jumpForce{};
        float maxJumpTime{};
        float minJumpTime{};
        float jumpBufferTime{};
        float pipeEntryBufferTime{};
        float sprintDecelerationTime{};
        float fireballCooldown{};
        float ceilingPushSpeed{};
        float stompThreshold{};
        float rayEdgeInset{};
        float groundRayInset{};
        float stompRayInset{};
        float headRayInset{};
        int jumpStartHeadCheckFrames{};
        float jumpStartHeadReach{};
        float jumpStartHeadProbeWidth{};
        float gapBridgeDistance{};
        float gapBridgeMinSpeed{};
        float deathBumpStrength{};
        float pipeTransitionDuration{};
        float pipeBlackScreenDuration{};
        float pipeTravelDistanceMultiplier{};
        float starFlashSpeed{};
        float flagSlideTimePerUnit{};
        float castleWalkSpeed{};
        float castleWalkDefaultDistance{};
        std::vector<int> flagPoints;
        std::vector<float> flagPointHeights;
        float debugRandomImpulse{};
        SwimData swim;
    };

    struct EnemyData
    {
        float baseSpeed{};
        float swimmingDeathGravity{};
        float swimmingDeathMaxFallSpeed{};
    };

    struct GoombaData
    {
        sf::Vector2f hitbox{};
        float mass{};
        float staticFriction{};
        float kineticFriction{};
        sf::Vector2f maxVelocity{};
        sf::Vector2f bumpImpulse{};
        float stompDespawnTime{};
    };

    struct KoopaData
    {
        sf::Vector2f hitbox{};
        float mass{};
        float staticFriction{};
        float kineticFriction{};
        sf::Vector2f maxVelocity{};
        float shellSpeed{};
        int baseComboIndex{};
        sf::Vector2f killImpulse{};
        sf::Vector2f bumpHopVelocity{};
        float shellWakeUpDelay{};
        float shellWakeUpDuration{};
        float ledgeLookAhead{};
        float ledgeRayLength{};
        float flightRange{};
        float flightPeriod{};
        float horizontalFlightRange{};
        float horizontalFlightPeriod{};
        float flightSwayRange{};
        float flightSwayPeriod{};
        float hopHeight{};
        float hopGravityScale{};
        float hopMaxFallSpeed{};
        int shellFrame{};
        int flippedShellFrame{};
        int shellWakeFrameCount{};
    };

    struct BuzzyBeetleData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int shellFrame{};
        int flippedShellFrame{};
        int shellWakeFrameCount{};
    };

    struct PiranhaPlantData
    {
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        float triggerDistance{};
        float riseHeight{};
        float riseEndTime{};
        float lowerStartTime{};
        float lowerEndTime{};
        float attackCooldown{};
    };

    struct CheepCheepData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int frameCount{};
        float frameTime{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        float greySpeed{};
        float redSpeed{};
        float bobSpeed{};
        float bobRange{};
        int points{};
        sf::Vector2f spawnIntervalRange{};
        int maxSpawned{};
        float spawnOffsetX{};
        std::vector<float> spawnHeights{};
        float spawnRedChance{};
        std::vector<std::pair<sf::Color, sf::Color>> greyColourSwaps{};
    };

    struct BlooperData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int frameCount{};
        int swimFrame{};
        int floatFrame{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        float speedStepTime{};
        float speedPerStep{};
        int maxSpeedStep{};
        float sinkSpeed{};
        float minFloatTime{};
        float attackHeightAboveFeet{};
        float minTopY{};
        float directionChecksPerSecond{};
        float hardDirectionChecksPerSecond{};
        int points{};
    };

    struct FlyingCheepCheepData
    {
        float launchSpeed{};
        float gravity{};
        float maxFallSpeed{};
        std::vector<float> horizontalSpeeds{};
        float walkingSpeedThreshold{};
        float despawnMargin{};
        int points{};
        int stompPoints{};
        std::vector<float> spawnDelays{};
        int maxSpawned{};
        std::vector<float> spawnOffsetsX{};
        float spawnBelowScreen{};
    };

    struct PodobooData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int frameCount{};
        float frameTime{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        sf::Vector2f launchSpeedRange{};
        float gravity{};
        float maxFallSpeed{};
        float firstJumpDelay{};
        std::vector<float> jumpIntervals{};
        float spawnBelowScreen{};
    };

    struct HammerBroData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int walkFrameCount{};
        float frameTime{};
        int throwFrame{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        float gravity{};
        float maxFallSpeed{};
        float highJumpSpeed{};
        float lowJumpSpeed{};
        float highJumpMinFeetY{};
        float lowJumpMaxFeetY{};
        float ignoreLandingTime{};
        sf::Vector2f jumpIntervalRange{};
        float shimmySpeed{};
        float shimmyTime{};
        float chaseDelay{};
        float chaseSpeed{};
        float throwInterval{};
        float throwChance{};
        float holdTime{};
        int points{};
        int stompPoints{};
        float deathBumpSpeed{};
        std::string hammerTexture{};
        sf::Vector2i hammerFrameSize{};
        int hammerFrameCount{};
        float hammerFrameTime{};
        sf::Vector2f hammerHoldOffset{};
        sf::Vector2f hammerSpeed{};
        float hammerGravity{};
        float hammerMaxFallSpeed{};
        sf::Vector2f hammerHitbox{};
        sf::Vector2f hammerHitboxOffset{};
        float hammerDespawnMargin{};
    };

    struct SpinyData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int eggFrame{};
        int walkFrame{};
        int frameCount{};
        float frameTime{};
        sf::Vector2f hitbox{};
        float mass{};
        float staticFriction{};
        float kineticFriction{};
        sf::Vector2f maxVelocity{};
        float eggLaunchSpeed{};
        float eggGravity{};
        float eggMaxFallSpeed{};
        float walkRightChance{};
        sf::Vector2f bumpImpulse{};
        int points{};
    };

    struct LakituData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        int normalFrame{};
        int duckFrame{};
        float duckTime{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        std::vector<float> baseSpeeds{};
        float speedStep{};
        float distanceStep{};
        float maxDistance{};
        float turnDeceleration{};
        float runningSpeedThreshold{};
        float fastScrollSpeed{};
        float catchUpSpeedMultiplier{};
        float scrollSampleTimeout{};
        float fleeSpeed{};
        float throwInterval{};
        float throwMinPlayerBottom{};
        float eggOffsetY{};
        int maxSpinies{};
        float respawnDelay{};
        float respawnOffsetX{};
        float respawnTop{};
        float despawnMargin{};
        float deathGravity{};
        float deathMaxFallSpeed{};
        float deathBumpSpeed{};
        int points{};
        int stompPoints{};
    };

    struct BulletBillData
    {
        std::string texture{};
        sf::Vector2i frameSize{};
        sf::Vector2f hitbox{};
        float hitboxOffsetY{};
        float speed{};
        float gravity{};
        float maxFallSpeed{};
        float despawnMargin{};
        int points{};
        int stompPoints{};
        std::string fireSound{};
        int maxBullets{};
        int cannonTickSlots{};
        int frenzyMaxBullets{};
        float frenzySpawnDelay{};
        float frenzySpawnOffsetX{};
        std::vector<float> frenzyHeights{};
        float cannonFrameTime{};
        float cannonPickChance{};
        float hardCannonPickChance{};
        int cannonTimerReset{};
        float playerTooCloseDistance{};
    };

    struct PowerUpData
    {
        float walkSpeed{};
        float pointsTextOffset{};
        sf::Vector2f hitbox{};
    };

    struct MushroomData
    {
        sf::Vector2f bumpImpulse{};
        float mass{};
        float staticFriction{};
    };

    struct StarData
    {
        float restitution{};
        sf::Vector2f maxVelocity{};
        float horizontalSpeed{};
        float bounceSpeed{};
    };

    struct FireBallData
    {
        sf::Vector2f launchImpulse{};
        float restitution{};
        float mass{};
        sf::Vector2f maxVelocity{};
    };

    struct BlockData
    {
        int multiCoinCount{};
        float debrisOffset{};
        float bumpAreaHalfWidth{};
        float bumpAreaHeight{};
    };

    struct VineData
    {
        std::string texture;
        sf::Vector2i frameSize{};
        int renderLayer{};
        float growSpeed{};
        std::string growSound;
        float colliderWidth{};
        float climbSpeed{};
        float climbOffsetX{};
        float regrabDelay{};
    };

    struct AirBubbleData
    {
        std::string texture;
        int maxBubbles{};
        std::vector<float> spawnDelays;
        std::vector<float> riseSpeeds;
        sf::Vector2f spawnOffset{};
        float removeY{};
    };

    struct SpringboardData
    {
        std::string texture;
        sf::Vector2i frameSize{};
        float stepDuration{};
        std::vector<float> stepOffsets;
        std::vector<int> stepFrames;
        int superJumpFirstStep{};
        float bounceHeight{};
        float superBounceHeight{};
        float exitHorizontalSpeedScale{};
        float exitMinHorizontalSpeed{};
    };

    struct BowserDisguise
    {
        std::string texture;
        sf::Vector2i frameSize{};
        sf::Vector2i frame{};
        std::optional<AreaTheme> theme;
    };

    struct BowserData
    {
        std::string texture;
        sf::Vector2i frameSize{};
        float frameDuration{};
        sf::Vector2f hitbox{};
        float headRaise{};
        float mass{};
        int activationDistance{};
        float walkSpeed{};
        std::vector<float> patrolRanges;
        std::vector<float> jumpIntervals;
        float jumpHeight{};
        float gravityScale{};
        float firstBreathDelay{};
        std::vector<float> breathDelays;
        std::vector<float> hardBreathDelays;
        float mouthOpenTime{};
        std::string fireTexture;
        sf::Vector2i fireFrameSize{};
        int fireFrameCount{};
        float fireFrameDuration{};
        sf::Vector2f fireHitbox{};
        sf::Vector2f fireHitboxOffset{};
        float fireSpeed{};
        float hardFireSpeed{};
        float fireVerticalSpeed{};
        sf::Vector2f fireSpawnOffset{};
        std::vector<float> fireHeights;
        float offscreenFireMargin{};
        std::vector<float> frenzyDelays;
        std::vector<float> hardFrenzyDelays;
        std::vector<float> frenzyFireHeights;
        float hammerThrowInterval{};
        float hammerThrowChance{};
        int maxHammers{};
        sf::Vector2f hammerHoldOffset{};
        std::string fireSound;
        std::string hitSound;
        int hitsToKill{};
        int killPoints{};
        std::unordered_map<std::string, BowserDisguise> disguises;
        std::string defaultDisguise;
        sf::Vector2f deathImpulse{};
    };

    struct CastleEndingData
    {
        std::string bridgeTexture;
        std::string chainTexture;
        std::string axeTexture;
        int axeFrameCount{};
        float axeFrameDuration{};
        sf::Vector2f axeHitbox{};
        std::string toadTexture;
        std::string princessTexture;
        float collapseInterval{};
        std::string collapseSound;
        float collapseEndDelay{};
        std::string bowserFallSound;
        std::string worldClearSound;
        float toadStopDistance{};
        int cameraLockTilesPastAxe{};
        float cameraPanSpeed{};
        std::string firstLine;
        std::string secondLine;
        std::string princessSecondLine;
        sf::Vector2f firstLineOffset{};
        sf::Vector2f secondLineOffset{};
        int textSize{};
        float secondLineDelay{};
        float finishDelay{};
    };

    struct MusicTrack
    {
        std::string name;
        std::string file;
    };

    struct MusicLoop
    {
        std::string file;
        std::uint64_t startSample{};
        std::uint64_t lengthSample{};
    };

    struct BackgroundData
    {
        std::string texture;
        sf::Color clearColor{};
        float offsetY{};
        bool hasTexture{};
        std::string music;
    };

    struct FireBarData
    {
        std::string spritePath;
        sf::Vector2i frameSize{};
        int frameCount{};
        float frameDuration{};
        int segmentCount{};
        int longSegmentCount{};
        float segmentSpacing{};
        float hitboxSize{};
        float normalRevolutionTime{};
        float fastRevolutionTime{};
        float startAngle{};
    };

    struct CastleData
    {
        std::string texture;
        sf::Vector2f flagOffset{};
    };

    struct PlatformData
    {
        std::string spritePath;
        float height{};
        float speed{};
        float rangePeakSpeed{};
        float riderStartSpeed{};
        float riderDetectionTolerance{};
        std::string ropeTexture;
        int ropeRenderLayer{};
        float dropAcceleration{};
        float dropMaxSpeed{};
        float balanceAcceleration{};
        float balanceMaxSpeed{};
        float balanceFallAcceleration{};
        float balanceTopLimit{};
        float balanceRopeTop{};
        float hardModeBalanceOffsetX{};
        int balanceBreakPoints{};
    };

    struct HudData
    {
        float pointsRiseSpeed{};
        float timerTickTime{};
        std::string warpZoneText;
        unsigned int warpZoneTextSize{};
        int warpZoneTextRowsAbovePipe{};
        std::string mainMenuGameText;
        std::string mainMenuEditorText;
        float mainMenuFirstOptionViewportY{};
        float mainMenuOptionSpacingViewportY{};
        std::string mainMenuCursorTexture;
        float mainMenuCursorScale{};
        float mainMenuCursorGap{};
        std::string pauseMenuContinueText;
        std::string pauseMenuReturnText;
        float pauseMenuFirstOptionViewportY{};
        float pauseMenuOptionSpacingViewportY{};
        sf::Color panelFillColor{};
        sf::Color panelOutlineColor{};
        float panelOutlineThickness{};
        float panelPaddingRatio{};
        int panelCanvasRenderLayer{};
    };

    struct EditorData
    {
        int loadMenuItemSpacing{};
        int loadMenuInitialSpacing{};
        int menuSelectorSpacing{};
        float menuRowSpacing{};
        float errorMessageDuration{};
        float saveMenuItemSpacing{};
        sf::Vector2f keyboardKeySize{};
        sf::Vector2f keyboardKeySpacing{};
        sf::Vector2f keyboardStartPosition{};
        unsigned int keyboardKeyTextSize{};
        unsigned int keyboardSpecialKeyTextSize{};
        int markerRenderLayer{};
        float selectorInitialMoveDelay{};
        float selectorRepeatMoveDelay{};
        std::string exitAreaMap{};
        unsigned int refusalTextSize{};
        float refusalTextViewportY{};
        unsigned int repeatZoneTextSize{};
        int repeatZoneTextRowsAbove{};
        int repeatZoneLabelRow{};
        float repeatZoneHintDuration{};
        std::string repeatZoneFromText{};
        std::string repeatZoneToText{};
        std::string repeatZonePathText{};
        std::string cameraUnlockedIcon{};
        std::string cameraLockedIcon{};
        std::string hardModeOffIcon{};
        std::string hardModeOnIcon{};
        std::string coverEverythingIcon{};
        std::string coverBackgroundIcon{};
        std::string coverModeBadgeSheet{};
        std::string exitIcon{};
        std::string exitConfirmText{};
        int loadMenuMaxVisibleItems{};
        std::string loadMenuMoreItemsText{};
        float menuInitialScrollDelay{};
        float menuRepeatScrollDelay{};
        int levelNameMaxLength{};
        int levelFileMaxBytes{};
        int levelFileMaxColumns{};
        int levelFileMaxMaps{};
        std::string levelServerUrl{};
    };

    using ColourSwaps = std::vector<std::pair<sf::Color, sf::Color>>;
    using CellColourSwaps = std::vector<std::pair<sf::Vector2i, ColourSwaps>>;

    struct CellCopy
    {
        sf::Vector2i cell;
        std::string sourceTexture;
        sf::Vector2i sourceCell;
    };

    // todo: next step is moving the entity component setups to data files as well, ECS style
    class GameData final : public diji::Singleton<GameData>
    {
    public:
        void Load();

        [[nodiscard]] const WorldData& GetWorldData() const { return m_WorldData; }
        [[nodiscard]] const PlayerData& GetPlayerData() const { return m_PlayerData; }
        [[nodiscard]] const EnemyData& GetEnemyData() const { return m_EnemyData; }
        [[nodiscard]] const GoombaData& GetGoombaData() const { return m_GoombaData; }
        [[nodiscard]] const KoopaData& GetKoopaData() const { return m_KoopaData; }
        [[nodiscard]] const PiranhaPlantData& GetPiranhaPlantData() const { return m_PiranhaPlantData; }
        [[nodiscard]] const CheepCheepData& GetCheepCheepData() const { return m_CheepCheepData; }
        [[nodiscard]] const BlooperData& GetBlooperData() const { return m_BlooperData; }
        [[nodiscard]] const FlyingCheepCheepData& GetFlyingCheepCheepData() const { return m_FlyingCheepCheepData; }
        [[nodiscard]] const PodobooData& GetPodobooData() const { return m_PodobooData; }
        [[nodiscard]] const HammerBroData& GetHammerBroData() const { return m_HammerBroData; }
        [[nodiscard]] const SpinyData& GetSpinyData() const { return m_SpinyData; }
        [[nodiscard]] const BuzzyBeetleData& GetBuzzyBeetleData() const { return m_BuzzyBeetleData; }
        [[nodiscard]] const LakituData& GetLakituData() const { return m_LakituData; }
        [[nodiscard]] const BulletBillData& GetBulletBillData() const { return m_BulletBillData; }
        [[nodiscard]] const PowerUpData& GetPowerUpData() const { return m_PowerUpData; }
        [[nodiscard]] const MushroomData& GetMushroomData() const { return m_MushroomData; }
        [[nodiscard]] const StarData& GetStarData() const { return m_StarData; }
        [[nodiscard]] const FireBallData& GetFireBallData() const { return m_FireBallData; }
        [[nodiscard]] const BlockData& GetBlockData() const { return m_BlockData; }
        [[nodiscard]] const PlatformData& GetPlatformData() const { return m_PlatformData; }
        [[nodiscard]] const CastleData& GetCastleData(const TileVariant variant) const { return variant == TileVariant::Big ? m_BigCastleData : m_SmallCastleData; }
        [[nodiscard]] const FireBarData& GetFireBarData() const { return m_FireBarData; }
        [[nodiscard]] const CastleEndingData& GetCastleEndingData() const { return m_CastleEndingData; }
        [[nodiscard]] const BowserData& GetBowserData() const { return m_BowserData; }
        [[nodiscard]] const BowserDisguise& GetBowserDisguise(const std::string& disguiseName) const;
        [[nodiscard]] const SpringboardData& GetSpringboardData() const { return m_SpringboardData; }
        [[nodiscard]] const AirBubbleData& GetAirBubbleData() const { return m_AirBubbleData; }
        [[nodiscard]] const VineData& GetVineData() const { return m_VineData; }
        [[nodiscard]] const HudData& GetHudData() const { return m_HudData; }
        [[nodiscard]] diji::PanelStyle GetPanelStyle() const;
        [[nodiscard]] const EditorData& GetEditorData() const { return m_EditorData; }
        [[nodiscard]] const std::unordered_map<TileId, TileInfo>& GetTiles() const { return m_Tiles; }
        [[nodiscard]] const TileInfo& GetTileInfo(TileId tileId) const;
        [[nodiscard]] const TileInfo* FindTileInfo(TileId tileId) const;
        [[nodiscard]] std::optional<TileId> FindItemBlockTileId(TileBuilder builder, BlockItem item) const;
        [[nodiscard]] const ColourSwaps* FindColourSwaps(const std::string& texturePath, AreaTheme theme) const;
        [[nodiscard]] int GetThemeFrameRow(const std::string& texturePath, AreaTheme theme) const;
        [[nodiscard]] const std::string& GetThemeMusic(AreaTheme theme) const;
        [[nodiscard]] const std::vector<MusicTrack>& GetMusicTracks() const { return m_MusicTracks; }
        [[nodiscard]] const std::vector<MusicLoop>& GetMusicLoops() const { return m_MusicLoops; }
        [[nodiscard]] const std::string& GetAutomaticMusicName() const { return m_AutomaticMusicName; }
        [[nodiscard]] const BackgroundData& GetBackgroundData(const std::string& background) const;
        [[nodiscard]] const CellColourSwaps* FindCellColourSwaps(const std::string& texturePath, AreaTheme theme) const;
        [[nodiscard]] const std::vector<CellCopy>* FindCellCopies(const std::string& texturePath, AreaTheme theme) const;

    private:
        WorldData m_WorldData;
        PlayerData m_PlayerData;
        EnemyData m_EnemyData;
        GoombaData m_GoombaData;
        KoopaData m_KoopaData;
        PiranhaPlantData m_PiranhaPlantData;
        CheepCheepData m_CheepCheepData;
        BlooperData m_BlooperData;
        FlyingCheepCheepData m_FlyingCheepCheepData;
        PodobooData m_PodobooData;
        HammerBroData m_HammerBroData;
        SpinyData m_SpinyData;
        BuzzyBeetleData m_BuzzyBeetleData;
        LakituData m_LakituData;
        BulletBillData m_BulletBillData;
        PowerUpData m_PowerUpData;
        MushroomData m_MushroomData;
        StarData m_StarData;
        FireBallData m_FireBallData;
        BlockData m_BlockData;
        PlatformData m_PlatformData;
        CastleData m_SmallCastleData;
        CastleData m_BigCastleData;
        FireBarData m_FireBarData;
        CastleEndingData m_CastleEndingData;
        BowserData m_BowserData;
        SpringboardData m_SpringboardData;
        AirBubbleData m_AirBubbleData;
        VineData m_VineData;
        HudData m_HudData;
        EditorData m_EditorData;
        std::unordered_map<TileId, TileInfo> m_Tiles;
        std::unordered_map<std::string, std::unordered_map<AreaTheme, ColourSwaps>> m_TextureColourSwaps;
        std::unordered_map<std::string, std::unordered_map<AreaTheme, int>> m_TextureFrameRows;
        std::unordered_map<std::string, std::unordered_map<AreaTheme, CellColourSwaps>> m_TextureCellColourSwaps;
        std::unordered_map<std::string, std::unordered_map<AreaTheme, std::vector<CellCopy>>> m_TextureCellCopies;
        std::unordered_map<AreaTheme, std::string> m_ThemeMusic;
        std::vector<MusicTrack> m_MusicTracks;
        std::vector<MusicLoop> m_MusicLoops;
        std::string m_AutomaticMusicName;
        std::unordered_map<std::string, BackgroundData> m_Backgrounds;

        void LoadWorldData();
        void LoadPlayerData();
        void LoadEnemyData();
        void LoadPowerUpData();
        void LoadBlockData();
        void LoadPlatformData();
        void LoadCastleData();
        void LoadFireBarData();
        void LoadBackgroundData();
        void LoadCastleEndingData();
        void LoadBowserData();
        void LoadSpringboardData();
        void LoadAirBubbleData();
        void LoadVineData();
        void LoadHudData();
        void LoadEditorData();
        void LoadTileData();
        void LoadPaletteData();
        void LoadMusicData();
    };
}
