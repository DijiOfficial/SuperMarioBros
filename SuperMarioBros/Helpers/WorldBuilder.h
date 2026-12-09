#pragma once
#include "LevelData.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <vector>
#include <SFML/Graphics/Rect.hpp>

namespace diji
{
    class Collider;
    class GameObject;
    enum class Directions;
}

namespace superMarioBros
{
    enum class TileBuilder : std::uint8_t;
    struct WorldData;
    struct TileInfo;
    class BulletBill;
    class Hammer;
    class Spiny;

    class WorldBuilder final
    {
    public:
        static void Init();
        static const diji::GameObject* SpawnFireBar(const diji::GameObject* world, const FireBarInfo& fireBarInfo, int colOffset = 0);
        static diji::GameObject* CreateWorld(const std::vector<TileId>& levelInfo, const int& rows, const int& cols, int colOffset = 0, const std::vector<PlatformInfo>& platforms = {}, const std::vector<BalanceLiftInfo>& balanceLifts = {}, const std::vector<FireBarInfo>& fireBars = {}, AreaTheme theme = AreaTheme::Overworld, const std::string& bowserDisguise = {}, bool isHardMode = false, BowserAttack bowserAttack = BowserAttack::Fire);
        static const diji::GameObject* CreatePlatform(const diji::GameObject* world, int row, int col, int width, const PlatformInfo* platformInfo, TileId tileId, bool isHardMode);
        [[nodiscard]] static std::vector<const diji::GameObject*> CreateTileObject(const diji::GameObject* world, int row, int col, TileId tile, AreaTheme theme = AreaTheme::Overworld, const std::string& bowserDisguise = {}, bool isHardMode = false, BowserAttack bowserAttack = BowserAttack::Fire);
        static void SpawnWarpEntrance(const diji::GameObject* world, const sf::Vector2i& cell, diji::Directions direction, const std::vector<TileId>& levelInfo, int cols, int colOffset = 0, const std::string& targetMap = {}, const std::string& targetLevel = {});
        static void SpawnWarpZoneTexts(const diji::GameObject* world, const std::vector<WarpInfo>& warps, int colOffset = 0, bool isVisibleOnSpawn = false);
        static void SpawnWarpArrival(const diji::GameObject* world, const sf::Vector2i& cell, WarpExitType exitType, int colOffset = 0);
        [[nodiscard]] static sf::Vector2f GetWarpArrivalPosition(const sf::Vector2i& cell, WarpExitType exitType, int colOffset = 0);
        [[nodiscard]] static std::string GetThemedTexture(const std::string& texturePath, AreaTheme theme);
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateCheepCheep(const sf::Vector2f& center, bool isRed);
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateFlyingCheepCheep(const sf::Vector2f& center, float horizontalSpeed);
        static void SpawnBowserFire(const sf::Vector2f& position, float targetY, float speed);
        static BulletBill* SpawnBulletBill(const sf::Vector2f& position, float horizontalSpeed);
        static Hammer* SpawnHammer(const sf::Vector2f& position);
        static Spiny* SpawnSpinyEgg(const sf::Vector2f& center);
        static void CreateWaterCurrents(const diji::GameObject* world, const std::vector<TileId>& levelInfo, int rows, int cols, int colOffset);

    private:
        using TileHandler = std::function<int(const diji::GameObject* world, int row, int col, const TileInfo& tile)>;
        inline static std::unordered_map<TileBuilder, TileHandler> m_Handlers;
        inline static AreaTheme m_CurrentTheme = AreaTheme::Overworld;
        inline static std::string m_CurrentBowserDisguise;
        inline static bool m_IsCurrentMapHardMode = false;
        inline static BowserAttack m_CurrentBowserAttack = BowserAttack::Fire;

        [[nodiscard]] static const WorldData& GetWorldData();
        static void AttachToWorldObject(const diji::GameObject* world, const diji::GameObject* object);
        static void AddEnemyCollider(diji::GameObject* enemy, const sf::Vector2f& originalHitboxSize, float spriteHeight);
        static diji::Collider* AddSwimmingEnemyCollider(diji::GameObject* enemy, const sf::Vector2f& originalHitboxSize, float offsetY);
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateSpiny(const sf::Vector2f& center, bool isEgg);
        static void SpawnForegroundTile(const diji::GameObject* world, int row, int col, const sf::Vector2i& atlasPos);
        [[nodiscard]] static const diji::GameObject* SpawnPlatformRope(float centerX);
        [[nodiscard]] static const diji::GameObject* SpawnBalanceRope(float centerX);
        static void SpawnVerticalPipeOverlay(const diji::GameObject* world, int row, int col);
        static void SpawnCastleEndingCharacter(const diji::GameObject* world, int row, int col, const std::string& texture, const std::string& objectName);
        static void SpawnSidePipeOverlay(const diji::GameObject* world, const sf::Vector2i& cell, const std::vector<TileId>& levelInfo, int cols, int colOffset);
        static void SpawnBonusAreaTrigger(const diji::GameObject* world, const sf::Vector2f& center, const sf::Vector2f& size, diji::Directions entranceDirection, const std::string& targetMap, const std::string& targetLevel);
        static void SpawnWarpZoneText(const diji::GameObject* world, const std::string& text, const sf::Vector2f& position, int activationMilestone, bool isVisibleOnSpawn);
        inline static std::vector<const diji::GameObject*> m_LastGameObjectsCreated;
    };
}
