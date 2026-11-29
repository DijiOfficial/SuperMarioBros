#pragma once
#include "Engine/Singleton/Singleton.h"

#include <string>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace superMarioBros
{
    static const std::string DATA_PATH = "../SuperMarioBros/Resources/data/";

    struct WorldData
    {
        float tileSize{};
        int maxLevelHeight{};
        float nesPixelsPerTile{};
        sf::Vector2f arenaSize{};
        float arenaTopOffset{};
        std::string groundMergeStopTiles;
        sf::Vector2f gravity{};
        sf::Color skyColor{};
        int bonusAreaColumnOffset{};
        int enemyActivationDistance{};
        int firstPlayerMilestone{};
        float backgroundScale{};
        sf::Vector2f fireworksSpawnArea{};
        float nesPixelSize{};
        sf::FloatRect arenaBounds{};
    };

    struct PlayerData
    {
        float spriteFrameTime{};
        float spriteScale{};
        float width{};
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
        float sprintDecelerationTime{};
        float fireballCooldown{};
        float ceilingPushSpeed{};
        float stompThreshold{};
        float stompRayOffset{};
        float deathBumpStrength{};
        float pipeTransitionDuration{};
        float pipeBlackScreenDuration{};
        float pipeTravelDistanceMultiplier{};
        float starFlashSpeed{};
        float flagSlideTimePerUnit{};
        std::vector<int> flagPoints;
        float debugRandomImpulse{};
    };

    struct EnemyData
    {
        float baseSpeed{};
        float maxHitboxHeight{};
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
        float shellWakeUpDelay{};
        float shellWakeUpDuration{};
        float ledgeLookAhead{};
        float ledgeRayLength{};
    };

    struct PiranhaPlantData
    {
        sf::Vector2f hitbox{};
        float heightScale{};
        float triggerDistance{};
        float riseHeight{};
        float riseEndTime{};
        float lowerStartTime{};
        float lowerEndTime{};
        float attackCooldown{};
    };

    struct PowerUpData
    {
        float walkSpeed{};
        float pointsTextOffset{};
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

    struct HudData
    {
        float pointsRiseSpeed{};
        float timerTickTime{};
    };

    struct EditorData
    {
        int loadMenuItemSpacing{};
        int loadMenuInitialSpacing{};
        int menuSelectorSpacing{};
        float errorMessageDuration{};
        float saveMenuItemSpacing{};
        sf::Vector2f keyboardKeySize{};
        sf::Vector2f keyboardKeySpacing{};
        sf::Vector2f keyboardStartPosition{};
        int markerRenderLayer{};
        float selectorInitialMoveDelay{};
        float selectorRepeatMoveDelay{};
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
        [[nodiscard]] const PowerUpData& GetPowerUpData() const { return m_PowerUpData; }
        [[nodiscard]] const MushroomData& GetMushroomData() const { return m_MushroomData; }
        [[nodiscard]] const StarData& GetStarData() const { return m_StarData; }
        [[nodiscard]] const FireBallData& GetFireBallData() const { return m_FireBallData; }
        [[nodiscard]] const BlockData& GetBlockData() const { return m_BlockData; }
        [[nodiscard]] const HudData& GetHudData() const { return m_HudData; }
        [[nodiscard]] const EditorData& GetEditorData() const { return m_EditorData; }

    private:
        WorldData m_WorldData;
        PlayerData m_PlayerData;
        EnemyData m_EnemyData;
        GoombaData m_GoombaData;
        KoopaData m_KoopaData;
        PiranhaPlantData m_PiranhaPlantData;
        PowerUpData m_PowerUpData;
        MushroomData m_MushroomData;
        StarData m_StarData;
        FireBallData m_FireBallData;
        BlockData m_BlockData;
        HudData m_HudData;
        EditorData m_EditorData;

        void LoadWorldData();
        void LoadPlayerData();
        void LoadEnemyData();
        void LoadPowerUpData();
        void LoadBlockData();
        void LoadHudData();
        void LoadEditorData();
    };
}
