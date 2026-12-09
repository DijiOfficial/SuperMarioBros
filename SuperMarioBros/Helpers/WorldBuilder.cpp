#include "WorldBuilder.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/CollisionShape.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/ShapeRender.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/ResourceManager.h"
#include "Engine/Singleton/SceneManager.h"
#include "Vector2iHash.h"
#include "../Components/Blocks/BaseBlock.h"
#include "../Components/Blocks/HiddenBlock/HiddenBlock.h"
#include "../Components/Blocks/SharedBehaviour/OneUpBrick.h"
#include "../Components/Blocks/SharedBehaviour/PowerUpBlock.h"
#include "../Components/Blocks/SharedBehaviour/StarBlock.h"
#include "../Components/Blocks/SharedBehaviour/VineBlock.h"
#include "../Components/Blocks/UniqueBehaviour/BreakableBlock.h"
#include "../Components/Blocks/UniqueBehaviour/MultiCoinBlock.h"
#include "../Components/Enemies/Blooper.h"
#include "../Components/Enemies/Bowser.h"
#include "../Components/Enemies/BowserFire.h"
#include "../Components/Enemies/BowserFlameSpawner.h"
#include "../Components/Enemies/BowserHead.h"
#include "../Components/Enemies/BulletBill.h"
#include "../Components/Enemies/BulletBillCannon.h"
#include "../Components/Enemies/CheepCheep.h"
#include "../Components/Enemies/CheepCheepSpawner.h"
#include "../Components/Enemies/FlyingCheepCheep.h"
#include "../Components/Enemies/GoombaAI.h"
#include "../Components/Enemies/Hammer.h"
#include "../Components/Enemies/HammerBro.h"
#include "../Components/Enemies/KoopaTroopa.h"
#include "../Components/Enemies/Lakitu.h"
#include "../Components/Enemies/PiranhaPlant.h"
#include "../Components/Enemies/Podoboo.h"
#include "../Components/Enemies/Spiny.h"
#include "../Components/Other/Coins/StaticCoin.h"
#include "../Components/Other/LevelObjects/BalanceLift.h"
#include "../Components/Other/LevelObjects/BonusArea.h"
#include "../Components/Other/LevelObjects/BridgePiece.h"
#include "../Components/Other/LevelObjects/CastleEnding.h"
#include "../Components/Other/LevelObjects/CastleFlag.h"
#include "../Components/Other/LevelObjects/CheckPoint.h"
#include "../Components/Other/LevelObjects/DropLift.h"
#include "../Components/Other/LevelObjects/FireBar.h"
#include "../Components/Other/LevelObjects/Flag.h"
#include "../Components/Other/LevelObjects/MovingPlatform.h"
#include "../Components/Other/LevelObjects/Springboard.h"
#include "../Components/Other/LevelObjects/WarpZoneText.h"
#include "../Components/Other/LevelObjects/WaterCurrent.h"
#include "../Core/GameState.h"
#include "../Singletons/GameData.h"
#include "../Singletons/GameManager.h"
#include "../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <memory>

void superMarioBros::WorldBuilder::Init()
{
    // 1) Create Ground (single tile, CreateWorld merges ground runs instead)
    m_Handlers[TileBuilder::Ground] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ GetWorldData().tileSize, GetWorldData().tileSize });

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetStatic(true);
        collider->SetTag("ground");
        // go->AddComponent<diji::ShapeRender>(false);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("WorldCollider", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };
    
    // 2) Lucky block
    m_Handlers[TileBuilder::LuckyBlock] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/luckyBlock.png", m_CurrentTheme), sf::Vector2i{50,50}, 6, 0.135f);
        go->GetComponent<diji::SpriteRenderComponent>()->SetStartingFrameX(1);
        go->GetComponent<diji::SpriteRenderComponent>()->SetUseGlobalClock(true);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{50,50});
        // go->AddComponent<diji::ShapeRender>(true);

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("luckyBlock");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();

        switch (tile.item)
        {
        case BlockItem::Coin:
            go->AddComponent<BaseBlock>(BaseBlock::ItemSpawnType::Coin);
            break;
        case BlockItem::Star:
            go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::StarPowerUp);
            break;
        case BlockItem::PowerUp:
            go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::PowerUp);
            break;
        case BlockItem::Vine:
            go->AddComponent<VineBlock>(BaseBlock::ItemSpawnType::None);
            break;
        case BlockItem::None:
        case BlockItem::MultiCoin:
            break;
        default:
            throw std::runtime_error("Lucky block tile '" + tile.name + "' has an unsupported item."); // todo: maybe dont throw? just do nothing instead
        }

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_luckyBlock", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };
    
    // 3) Bricks and hidden blocks
    m_Handlers[TileBuilder::Brick] = m_Handlers[TileBuilder::HiddenBlock] =
    [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/breakableBlock.png", m_CurrentTheme), sf::Vector2i{50,50}, 1, 0.0f); // todo: replace with new skin
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{50,50});
        // go->AddComponent<diji::ShapeRender>(true);

        const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
        spr->SetStartingFrameX(1);
        spr->SetStartingFrameY(GameData::GetInstance().GetThemeFrameRow("graphics/breakableBlock.png", m_CurrentTheme));
        spr->SetLooping(false);
        spr->SkipStart();
        spr->UpdateFrame();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("breakBlock");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();

        if (tile.builder == TileBuilder::HiddenBlock)
        {
            BaseBlock::ItemSpawnType itemSpawnType = BaseBlock::ItemSpawnType::None;
            switch (tile.item)
            {
            case BlockItem::Coin:
            case BlockItem::MultiCoin:
                itemSpawnType = BaseBlock::ItemSpawnType::Coin;
                break;
            case BlockItem::PowerUp:
                itemSpawnType = BaseBlock::ItemSpawnType::PowerUp;
                break;
            case BlockItem::Star:
                itemSpawnType = BaseBlock::ItemSpawnType::StarPowerUp;
                break;
            case BlockItem::OneUp:
                itemSpawnType = BaseBlock::ItemSpawnType::OneUpMushroom;
                break;
            case BlockItem::None:
            case BlockItem::Vine:
                break;
            }

            go->AddComponent<HiddenBlock>(itemSpawnType);
            collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
            collider->SetTag("HiddenBlock");
        }
        else
        {
            switch (tile.item)
            {
            case BlockItem::None:
                go->AddComponent<BreakableBlock>(BaseBlock::ItemSpawnType::None);
                go->GetComponent<BreakableBlock>()->SetDebrisTexture(GetThemedTexture("graphics/blockDebris.png", m_CurrentTheme));
                break;
            case BlockItem::Star:
                go->AddComponent<StarBlock>(BaseBlock::ItemSpawnType::StarPowerUp);
                break;
            case BlockItem::MultiCoin:
                go->AddComponent<MultiCoinBlock>(BaseBlock::ItemSpawnType::Coin);
                break;
            case BlockItem::PowerUp:
                go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::PowerUp);
                break;
            case BlockItem::OneUp:
                go->AddComponent<OneUpBrick>(BaseBlock::ItemSpawnType::OneUpMushroom);
                break;
            case BlockItem::Vine:
                go->AddComponent<VineBlock>(BaseBlock::ItemSpawnType::None);
                break;
            default:
                throw std::runtime_error("Brick tile '" + tile.name + "' has an unsupported item.");
            }
        }

        if (auto* block = go->GetComponent<BaseBlock>())
            block->SetEmptyBlockTexture(GetThemedTexture("graphics/luckyBlock.png", m_CurrentTheme));

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_breakableBlock", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 4) Goomba
    m_Handlers[TileBuilder::Goomba] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/goomba.png", m_CurrentTheme), sf::Vector2i{50,50}, 2, 0.15f);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);
        const GoombaData& goombaData = GameData::GetInstance().GetGoombaData();
        AddEnemyCollider(go.get(), goombaData.hitbox, 50.0f);
        go->AddComponent<GoombaAI>();
        go->GetComponent<GoombaAI>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetRestitution(0.0f);
        collider->SetMass(goombaData.mass);
        collider->SetStaticFriction(goombaData.staticFriction);
        collider->SetKineticFriction(goombaData.kineticFriction);
        collider->SetMaxVelocity(goombaData.maxVelocity);
        collider->SetGenerateHitEvents(true);
        collider->SetTag("enemy");

        GameManager::GetInstance().AddEnemyCollider(collider);

        if (tile.hasHalfTileOffset)
        {
            center.x += 25.0f;
            go->GetComponent<GoombaAI>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance - 1);
        }

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_Goomba", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 5) Flag pole
    m_Handlers[TileBuilder::FlagPole] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        // pole collider
        const sf::Vector2f poleSize = { 24.0f, 16.0f * GetWorldData().tileSize };
        const sf::Vector2f poleCenter = { center.x, bottom + 10.0f * GetWorldData().tileSize - poleSize.y * 0.5f };

        auto pole = std::make_unique<diji::GameObject>();
        pole->SetObjectPosition(poleCenter);
        pole->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, poleSize);

        const auto poleCollider = pole->GetComponent<diji::Collider>();
        poleCollider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
        poleCollider->SetTag("flagPole");
        poleCollider->SetAffectedByGravity(false);
        poleCollider->SetStatic(true);
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_endPole", std::move(pole), poleCenter);
        AttachToWorldObject(world, object);

        // flag
        auto flag = std::make_unique<diji::GameObject>();
        flag->SetObjectPosition(center);
        flag->AddComponent<diji::TextureComp>("graphics/flag.png");
        flag->AddComponent<diji::Render>();
        flag->AddComponent<Flag>();
        const auto object2 = diji::SceneManager::GetInstance().SpawnGameObject("E_flag", std::move(flag), center - sf::Vector2f{ 25.0f, 100.0f });
        AttachToWorldObject(world, object2);

        // pole top
        auto poleTop = std::make_unique<diji::GameObject>();
        poleTop->SetObjectPosition(center);
        poleTop->AddComponent<diji::TextureComp>(GetThemedTexture("graphics/poleTop.png", m_CurrentTheme));
        poleTop->AddComponent<diji::Render>();
        const auto object3 = diji::SceneManager::GetInstance().SpawnGameObject("E_poleTop", std::move(poleTop), center - sf::Vector2f{ 0.0f, 75.0f });
        AttachToWorldObject(world, object3);

        return 1;
    };

    // 6) Castle
    m_Handlers[TileBuilder::Castle] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const CastleData& castleData = GameData::GetInstance().GetCastleData(tile.variant);
        const float tileSize = GetWorldData().tileSize;
        const float castleHeight = static_cast<float>(diji::ResourceManager::GetInstance().LoadTexture(castleData.texture).GetSize().y);
        const sf::Vector2f center = { static_cast<float>(col) * tileSize + tileSize * 0.5f, static_cast<float>(row + 1) * tileSize - castleHeight * 0.5f };

        auto castle = std::make_unique<diji::GameObject>();
        castle->SetObjectPosition(center);
        castle->AddComponent<diji::TextureComp>(GetThemedTexture(castleData.texture, m_CurrentTheme));
        castle->AddComponent<diji::Render>();
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("D_castle", std::move(castle), center);
        AttachToWorldObject(world, object);

        const sf::Vector2f flagPosition = center + castleData.flagOffset;
        auto castleFlag = std::make_unique<diji::GameObject>();
        castleFlag->SetObjectPosition(flagPosition);
        castleFlag->AddComponent<diji::TextureComp>("graphics/castleFlag.png");
        castleFlag->AddComponent<diji::Render>();
        castleFlag->AddComponent<CastleFlag>();
        castleFlag->SetRenderLayer(-1);
        const auto object2 = diji::SceneManager::GetInstance().SpawnGameObject("C_castleFlag", std::move(castleFlag), flagPosition);
        AttachToWorldObject(world, object2);

        return 1;
    };

    // 7) Koopa (green, red and Buzzy Beetle)
    m_Handlers[TileBuilder::Koopa] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        const bool isRedKoopa = tile.variant == TileVariant::Red;
        const bool isBuzzyBeetle = tile.variant == TileVariant::BuzzyBeetle;
        const KoopaData& koopaData = GameData::GetInstance().GetKoopaData();
        if (isBuzzyBeetle)
        {
            const BuzzyBeetleData& buzzyBeetleData = GameData::GetInstance().GetBuzzyBeetleData();
            go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(buzzyBeetleData.texture, m_CurrentTheme), buzzyBeetleData.frameSize, 2, 0.15f);
            AddEnemyCollider(go.get(), koopaData.hitbox, static_cast<float>(buzzyBeetleData.frameSize.y));
        }
        else
        {
            go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(isRedKoopa ? "graphics/koopaTroopaRed.png" : "graphics/koopaTroopa.png", m_CurrentTheme), sf::Vector2i{50,75}, 2, 0.15f);
            AddEnemyCollider(go.get(), koopaData.hitbox, 75.0f);
        }

        go->SetRenderLayer(GetWorldData().enemyRenderLayer);
        go->AddComponent<KoopaTroopa>(isRedKoopa, tile.isFlying, isBuzzyBeetle, tile.isFlyingHorizontally);
        go->GetComponent<KoopaTroopa>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        const auto colComp = go->GetComponent<diji::Collider>();
        colComp->SetRestitution(0.0f);
        colComp->SetMass(koopaData.mass);
        colComp->SetStaticFriction(koopaData.staticFriction);
        colComp->SetKineticFriction(koopaData.kineticFriction);
        colComp->SetMaxVelocity(koopaData.maxVelocity);
        colComp->SetGenerateHitEvents(true);
        colComp->SetTag("koopa");

        if (tile.hasHalfTileOffset)
        {
            center.x += 25.0f;
            go->GetComponent<KoopaTroopa>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance - 1);
        }

        GameManager::GetInstance().AddEnemyCollider(colComp);
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject(isBuzzyBeetle ? "buzzyBeetle" : "E_Koopa", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 8) Foreground tiles
    m_Handlers[TileBuilder::Foreground] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        SpawnForegroundTile(world, row, col, tile.backgroundCell);
        return 1;
    };

    // 9) Static coin
    m_Handlers[TileBuilder::StaticCoin] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/staticCoin.png", m_CurrentTheme), sf::Vector2i{50,50}, 6, 0.135f);
        go->GetComponent<diji::SpriteRenderComponent>()->SetUseGlobalClock(true);
        go->SetRenderLayer(GetWorldData().coinRenderLayer);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{50,50});
        go->AddComponent<StaticCoin>();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("coin");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();
        collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("K_StaticCoin", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 10) Checkpoint
    m_Handlers[TileBuilder::CheckPoint] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<CheckPoint>();
        go->GetComponent<CheckPoint>()->SetActivationMilestone(col);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_checkPoint", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 11) Piranha plant
    m_Handlers[TileBuilder::PiranhaPlant] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 50.0f, bottom + 45.0f };

        auto plant = std::make_unique<diji::GameObject>();
        plant->SetObjectPosition(center);
        plant->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/piranhaPlant.png", m_CurrentTheme), sf::Vector2i{50,75}, 2, 0.135f);
        plant->SetRenderLayer(GetWorldData().enemyRenderLayer);
        const PiranhaPlantData& piranhaPlantData = GameData::GetInstance().GetPiranhaPlantData();
        plant->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, piranhaPlantData.hitbox * GetWorldData().nesPixelSize);
        plant->GetComponent<diji::Collider>()->SetColliderOffset(sf::Vector2f{ 0.0f, piranhaPlantData.hitboxOffsetY });
        // plant->AddComponent<diji::ShapeRender>(true);
        plant->AddComponent<PiranhaPlant>();
        plant->GetComponent<PiranhaPlant>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        plant->SetActive(false);

        const auto collider = plant->GetComponent<diji::Collider>();
        collider->SetIsMoveable(false);
        collider->SetCanSleep(false);
        collider->SetTag("plant");
        collider->SetAffectedByGravity(false);
        collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("BA_PiranhaPlant", std::move(plant), center);
        AttachToWorldObject(world, object);

        const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
        if (isInEditor == false || LevelEditorManager::GetInstance().IsPlayTesting())
            SpawnVerticalPipeOverlay(world, row, col);

        // spawn a ground collider under the plant (mirrors original)
        auto ground = std::make_unique<diji::GameObject>();
        ground->SetObjectPosition(center);
        ground->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{GetWorldData().tileSize, GetWorldData().tileSize});

        const auto groundCollider = ground->GetComponent<diji::Collider>();
        groundCollider->SetStatic(true);
        groundCollider->SetTag("ground");
        const auto object2 = diji::SceneManager::GetInstance().SpawnGameObject("WorldCollider", std::move(ground), center - sf::Vector2f{ 25.0f, 20.0f });
        AttachToWorldObject(world, object2);

        return 1;
    };

    // 12) Used block
    m_Handlers[TileBuilder::UsedBlock] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/luckyBlock.png", m_CurrentTheme), sf::Vector2i{50,50}, 1, 0.0f);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ GetWorldData().tileSize, GetWorldData().tileSize });
        // go->AddComponent<diji::ShapeRender>(true);

        const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
        spr->SetStartingFrameX(0);
        spr->SetLooping(false);
        spr->SkipStart();
        spr->UpdateFrame();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetStatic(true);
        collider->SetTag("ground");

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_usedBlock", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 14) Bridge
    m_Handlers[TileBuilder::Bridge] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::TextureComp>(GameData::GetInstance().GetCastleEndingData().bridgeTexture);
        go->AddComponent<diji::Render>();
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ GetWorldData().tileSize, GetWorldData().tileSize });
        go->AddComponent<BridgePiece>();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("bridge");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_bridge", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 15) Bridge chain
    m_Handlers[TileBuilder::BridgeChain] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::TextureComp>(GameData::GetInstance().GetCastleEndingData().chainTexture);
        go->AddComponent<diji::Render>();
        go->AddComponent<BridgePiece>();

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("D_bridgeChain", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 16) Axe
    m_Handlers[TileBuilder::Axe] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const CastleEndingData& castleEndingData = GameData::GetInstance().GetCastleEndingData();
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(castleEndingData.axeTexture, sf::Vector2i{ 50, 50 }, castleEndingData.axeFrameCount, castleEndingData.axeFrameDuration);
        go->GetComponent<diji::SpriteRenderComponent>()->SetUseGlobalClock(true);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, castleEndingData.axeHitbox);
        go->AddComponent<CastleEnding>();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
        collider->SetTag("axe");
        collider->SetAffectedByGravity(false);
        collider->SetStatic(true);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_axe", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 17) Toad
    m_Handlers[TileBuilder::Toad] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        SpawnCastleEndingCharacter(world, row, col, GameData::GetInstance().GetCastleEndingData().toadTexture, "D_toad");
        return 1;
    };

    m_Handlers[TileBuilder::Princess] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        SpawnCastleEndingCharacter(world, row, col, GameData::GetInstance().GetCastleEndingData().princessTexture, "D_princess");
        return 1;
    };

    // 19) Springboard
    m_Handlers[TileBuilder::Springboard] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const SpringboardData& springboardData = GameData::GetInstance().GetSpringboardData();
        const float tileSize = GetWorldData().tileSize;
        const sf::Vector2f frameSize = static_cast<sf::Vector2f>(springboardData.frameSize);
        const sf::Vector2f center = { static_cast<float>(col) * tileSize + tileSize * 0.5f, static_cast<float>(row + 1) * tileSize - frameSize.y * 0.5f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(springboardData.texture, m_CurrentTheme), springboardData.frameSize, 1, 0.0f);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, frameSize);
        go->AddComponent<Springboard>();

        const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
        spr->SetStartingFrameX(0);
        spr->SetLooping(false);
        spr->SkipStart();
        spr->UpdateFrame();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetStatic(true);
        collider->SetTag("springboard");

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("springboard", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 18) Bowser
    m_Handlers[TileBuilder::Bowser] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const BowserData& bowserData = GameData::GetInstance().GetBowserData();
        const float tileSize = GetWorldData().tileSize;
        const sf::Vector2f frameSize = static_cast<sf::Vector2f>(bowserData.frameSize);
        const sf::Vector2f center = { static_cast<float>(col) * tileSize + frameSize.x * 0.5f, static_cast<float>(row + 1) * tileSize - frameSize.y * 0.5f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(bowserData.texture, bowserData.frameSize, 2, bowserData.frameDuration);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);
        const float bodyOffsetY = (frameSize.y - bowserData.hitbox.y) * 0.5f;
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, bowserData.hitbox);
        go->GetComponent<diji::Collider>()->SetColliderOffset(sf::Vector2f{ bowserData.hitbox.x * 0.5f, bodyOffsetY });
        const BowserDisguise& disguise = GameData::GetInstance().GetBowserDisguise(m_CurrentBowserDisguise);
        go->AddComponent<Bowser>(GetThemedTexture(disguise.texture, disguise.theme.value_or(m_CurrentTheme)), disguise.frameSize, disguise.frame, m_IsCurrentMapHardMode, m_CurrentBowserAttack);
        go->GetComponent<Bowser>()->SetActivationMilestone(col - bowserData.activationDistance);
        go->SetActive(false);

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetRestitution(0.0f);
        collider->SetMass(bowserData.mass);
        collider->SetAffectedByGravity(false);
        collider->SetGenerateHitEvents(true);
        collider->SetTag("bowser");

        GameManager::GetInstance().AddEnemyCollider(collider);

        Bowser* bowserCompPtr = go->GetComponent<Bowser>();
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("bowser", std::move(go), center);
        AttachToWorldObject(world, object);

        const sf::Vector2f headCenter = center + sf::Vector2f{ -bowserData.hitbox.x * 0.5f, bodyOffsetY - bowserData.headRaise };
        auto head = std::make_unique<diji::GameObject>();
        head->SetObjectPosition(headCenter);
        head->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, bowserData.hitbox);
        head->AddComponent<BowserHead>(bowserCompPtr);
        head->SetActive(false);

        const auto headCollider = head->GetComponent<diji::Collider>();
        headCollider->SetIsMoveable(false);
        headCollider->SetCanSleep(false);
        headCollider->SetAffectedByGravity(false);
        headCollider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
        headCollider->SetTag("bowser");

        const auto headObject = diji::SceneManager::GetInstance().SpawnGameObject("bowserHead", std::move(head), headCenter);
        headObject->AttachToObject(object, true);
        bowserCompPtr->SetHead(headObject);
        return 1;
    };

    // 20) Cheep Cheep (grey and red)
    m_Handlers[TileBuilder::CheepCheep] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = CreateCheepCheep(center, tile.variant == TileVariant::Red);
        go->GetComponent<CheepCheep>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        GameManager::GetInstance().AddEnemyCollider(go->GetComponent<diji::Collider>());

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("cheepCheep", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 21) Cheep Cheep spawner start and stop markers
    m_Handlers[TileBuilder::CheepCheepSpawner] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);

        const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
        if (isInEditor && LevelEditorManager::GetInstance().IsPlayTesting() == false)
        {
            go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/enemies_sheet_selection.png", m_CurrentTheme), sf::Vector2i{50,50}, 1, 0.0f);
            go->SetRenderLayer(GetWorldData().enemyRenderLayer);

            const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
            spr->SetStartingFrame(tile.paletteCells.front().x, tile.paletteCells.front().y);
            spr->SetLooping(false);
            spr->SkipStart();
            spr->UpdateFrame();
        }
        else
        {
            go->AddComponent<CheepCheepSpawner>(tile.isStopMarker, tile.frenzy);
            go->GetComponent<CheepCheepSpawner>()->SetActivationMilestone(col);
        }

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("cheepCheepSpawner", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 22) Blooper
    m_Handlers[TileBuilder::Blooper] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const BlooperData& blooperData = GameData::GetInstance().GetBlooperData();
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(blooperData.texture, m_CurrentTheme), blooperData.frameSize, blooperData.frameCount, 0.0f);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);

        const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
        spr->Pause();
        spr->SkipStart();
        spr->SetCurrentAnimationFrame(blooperData.swimFrame);
        spr->UpdateFrame();

        const auto collider = AddSwimmingEnemyCollider(go.get(), blooperData.hitbox, blooperData.hitboxOffsetY);
        go->AddComponent<Blooper>(m_IsCurrentMapHardMode);
        go->GetComponent<Blooper>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        GameManager::GetInstance().AddEnemyCollider(collider);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("blooper", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 23) Podoboo
    m_Handlers[TileBuilder::Podoboo] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const PodobooData& podobooData = GameData::GetInstance().GetPodobooData();
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(podobooData.texture, podobooData.frameSize, podobooData.frameCount, podobooData.frameTime);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);

        const auto collider = AddSwimmingEnemyCollider(go.get(), podobooData.hitbox, podobooData.hitboxOffsetY);
        collider->SetTag("podoboo");
        go->AddComponent<Podoboo>();
        go->GetComponent<Podoboo>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        GameManager::GetInstance().AddEnemyCollider(collider);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("podoboo", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 24) Bowser flame frenzy marker
    m_Handlers[TileBuilder::BowserFlameSpawner] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);

        const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
        if (isInEditor && LevelEditorManager::GetInstance().IsPlayTesting() == false)
        {
            go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/enemies_sheet_selection.png", m_CurrentTheme), sf::Vector2i{50,50}, 1, 0.0f);
            go->SetRenderLayer(GetWorldData().enemyRenderLayer);

            const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
            spr->SetStartingFrame(tile.paletteCells.front().x, tile.paletteCells.front().y);
            spr->SetLooping(false);
            spr->SkipStart();
            spr->UpdateFrame();
        }
        else
        {
            go->AddComponent<BowserFlameSpawner>(m_IsCurrentMapHardMode);
            go->GetComponent<BowserFlameSpawner>()->SetActivationMilestone(col);
        }

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("bowserFlameSpawner", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 25) Hammer Bro
    m_Handlers[TileBuilder::HammerBro] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const HammerBroData& hammerBroData = GameData::GetInstance().GetHammerBroData();
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float top = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, top + GetWorldData().tileSize - static_cast<float>(hammerBroData.frameSize.y) * 0.5f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(hammerBroData.texture, hammerBroData.frameSize, hammerBroData.walkFrameCount, hammerBroData.frameTime);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);

        const auto collider = AddSwimmingEnemyCollider(go.get(), hammerBroData.hitbox, hammerBroData.hitboxOffsetY);
        go->AddComponent<HammerBro>();
        go->GetComponent<HammerBro>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        GameManager::GetInstance().AddEnemyCollider(collider);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("hammerBro", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    m_Handlers[TileBuilder::Spiny] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float top = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, top + 25.0f };

        auto go = CreateSpiny(center, false);
        go->GetComponent<Spiny>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("spiny", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    m_Handlers[TileBuilder::Lakitu] = [](const diji::GameObject* world, const int row, const int col, const TileInfo&) -> int
    {
        const LakituData& lakituData = GameData::GetInstance().GetLakituData();
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float top = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, top + static_cast<float>(lakituData.frameSize.y) * 0.5f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>(lakituData.texture, lakituData.frameSize, 1, 0.0f);
        go->SetRenderLayer(GetWorldData().enemyRenderLayer);

        const auto collider = AddSwimmingEnemyCollider(go.get(), lakituData.hitbox, lakituData.hitboxOffsetY);
        go->AddComponent<Lakitu>();
        go->GetComponent<Lakitu>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance);
        go->SetActive(false);

        GameManager::GetInstance().AddEnemyCollider(collider);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("lakitu", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    m_Handlers[TileBuilder::BulletBillCannon] = [](const diji::GameObject* world, const int row, const int col, const TileInfo& tile) -> int
    {
        (void)m_Handlers[TileBuilder::Ground](world, row, col, tile);

        const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
        if (isInEditor && LevelEditorManager::GetInstance().IsPlayTesting() == false)
            return 1;

        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float top = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, top + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<BulletBillCannon>(m_IsCurrentMapHardMode);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("bulletBillCannon", std::move(go), center);
        AttachToWorldObject(world, object);
        SpawnForegroundTile(world, row, col, tile.backgroundCell);
        return 1;
    };
}

void superMarioBros::WorldBuilder::SpawnWarpEntrance(const diji::GameObject* world, const sf::Vector2i& cell, const diji::Directions direction, const std::vector<TileId>& levelInfo, const int cols, const int colOffset, const std::string& targetMap, const std::string& targetLevel)
{
    const int row = cell.y;
    const int col = cell.x + colOffset;

    switch (direction)
    {
    case diji::Directions::Down:
    {
        SpawnVerticalPipeOverlay(world, row, col);

        const sf::Vector2f center = { static_cast<float>(col + 1) * GetWorldData().tileSize, static_cast<float>(row) * GetWorldData().tileSize - 10.0f };
        SpawnBonusAreaTrigger(world, center, sf::Vector2f{ GetWorldData().tileSize * 2.0f * 0.8f, 20.0f }, direction, targetMap, targetLevel);
        break;
    }
    case diji::Directions::Right:
    {
        SpawnSidePipeOverlay(world, cell, levelInfo, cols, colOffset);

        const sf::Vector2f center = { static_cast<float>(col) * GetWorldData().tileSize - 10.0f, static_cast<float>(row + 1) * GetWorldData().tileSize };
        SpawnBonusAreaTrigger(world, center, sf::Vector2f{ 20.0f, GetWorldData().tileSize * 2.0f }, direction, targetMap, targetLevel);
        break;
    }
    case diji::Directions::Left:
    case diji::Directions::Up:
    case diji::Directions::None:
        throw std::runtime_error("Warp entrance direction is not supported yet.");
    }
}

void superMarioBros::WorldBuilder::SpawnWarpZoneTexts(const diji::GameObject* world, const std::vector<WarpInfo>& warps, const int colOffset, const bool isVisibleOnSpawn)
{
    const float tileSize = GetWorldData().tileSize;
    const HudData& hudData = GameData::GetInstance().GetHudData();

    bool hasWarpZone = false;
    int leftmostCol = 0;
    int topRow = 0;
    float minCenterX = 0.0f;
    float maxCenterX = 0.0f;

    for (const WarpInfo& warp : warps)
    {
        if (warp.targetLevel.empty())
            continue;

        const sf::Vector2i& cell = warp.entrance.cell;
        const float pipeCenterX = static_cast<float>(cell.x + colOffset + 1) * tileSize;
        if (hasWarpZone == false)
        {
            leftmostCol = cell.x;
            topRow = cell.y;
            minCenterX = pipeCenterX;
            maxCenterX = pipeCenterX;
            hasWarpZone = true;
        }

        leftmostCol = std::min(leftmostCol, cell.x);
        topRow = std::min(topRow, cell.y);
        minCenterX = std::min(minCenterX, pipeCenterX);
        maxCenterX = std::max(maxCenterX, pipeCenterX);
    }

    if (hasWarpZone == false)
        return;

    const int activationMilestone = std::max(leftmostCol - GetWorldData().enemyActivationDistance, 1) + colOffset;

    for (const WarpInfo& warp : warps)
    {
        if (warp.targetLevel.empty())
            continue;

        const sf::Vector2i& cell = warp.entrance.cell;
        const std::string worldNumber = warp.targetLevel.substr(0, warp.targetLevel.find('-'));
        const sf::Vector2f numberPosition{ static_cast<float>(cell.x + colOffset + 1) * tileSize, (static_cast<float>(cell.y) - 0.5f) * tileSize };
        SpawnWarpZoneText(world, worldNumber, numberPosition, activationMilestone, isVisibleOnSpawn);
    }

    const sf::Vector2f welcomePosition{ (minCenterX + maxCenterX) * 0.5f, (static_cast<float>(topRow - hudData.warpZoneTextRowsAbovePipe) + 0.5f) * tileSize };
    SpawnWarpZoneText(world, hudData.warpZoneText, welcomePosition, activationMilestone, isVisibleOnSpawn);
}

void superMarioBros::WorldBuilder::SpawnWarpArrival(const diji::GameObject* world, const sf::Vector2i& cell, const WarpExitType exitType, const int colOffset)
{
    if (exitType != WarpExitType::RiseFromPipe) return;

    SpawnVerticalPipeOverlay(world, cell.y, cell.x + colOffset);
}

sf::Vector2f superMarioBros::WorldBuilder::GetWarpArrivalPosition(const sf::Vector2i& cell, const WarpExitType exitType, const int colOffset)
{
    // the player is centered on the 2 tiles wide footprint starting at the cell
    const float x = static_cast<float>(cell.x + colOffset + 1) * GetWorldData().tileSize;

    if (exitType == WarpExitType::Drop)
        return sf::Vector2f{ x, (static_cast<float>(cell.y) + 0.5f) * GetWorldData().tileSize };

    return sf::Vector2f{ x, static_cast<float>(cell.y) * GetWorldData().tileSize };
}

diji::GameObject* superMarioBros::WorldBuilder::CreateWorld(const std::vector<TileId>& levelInfo, const int& rows, const int& cols, const int colOffset, const std::vector<PlatformInfo>& platforms, const std::vector<BalanceLiftInfo>& balanceLifts, const std::vector<FireBarInfo>& fireBars, const AreaTheme theme, const std::string& bowserDisguise, const bool isHardMode, const BowserAttack bowserAttack)
{
    Init();
    m_CurrentTheme = theme;
    m_CurrentBowserDisguise = bowserDisguise;
    m_IsCurrentMapHardMode = isHardMode;
    m_CurrentBowserAttack = bowserAttack;
    const auto world = diji::SceneManager::GetInstance().SpawnGameObject("WorldLevel", std::make_unique<diji::GameObject>(), sf::Vector2f{ 0.0f, 0.0f });
    const GameData& gameData = GameData::GetInstance();

    auto attachToWorldObject = [&](const diji::GameObject* object) -> void
    {
        object->AttachToObject(world, true);
    };

    // 1) Create Ground, merging each horizontal run of ground tiles into one collider
    const auto mergeGround = [&](const int row, const int col) -> int
    {
        const int startC = col;
        int c = col;
        while (c < cols && gameData.GetTileInfo(levelInfo[row * cols + c]).builder == TileBuilder::Ground)
            ++c;
        const int len = c - startC;

        const float left = static_cast<float>(startC + colOffset) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const float width  = static_cast<float>(len) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + width * 0.5f, bottom + GetWorldData().tileSize * 0.5f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ static_cast<float>(len) * GetWorldData().tileSize, GetWorldData().tileSize });

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetStatic(true);
        collider->SetTag("ground");
        // go->AddComponent<diji::ShapeRender>(false);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("WorldCollider", std::move(go), center);
        attachToWorldObject(object);
        return len;
    };

    // 2) Create Platforms, merging each horizontal run of platform tiles into one platform
    std::unordered_map<sf::Vector2i, const diji::GameObject*, Vector2iHash> createdPlatforms;
    const auto mergePlatform = [&](const int row, const int col) -> int
    {
        const TileId platformId = levelInfo[row * cols + col];
        const bool hasFixedWidth = gameData.GetTileInfo(platformId).platformWidth > 0.0f;
        int c = col + 1;
        while (hasFixedWidth == false && c < cols && levelInfo[row * cols + c] == platformId)
            ++c;
        const int width = c - col;

        const auto it = std::ranges::find(platforms, sf::Vector2i{ col, row }, &PlatformInfo::cell);
        createdPlatforms[sf::Vector2i{ col, row }] = CreatePlatform(world, row, col + colOffset, width, it != platforms.end() ? &*it : nullptr, platformId, m_IsCurrentMapHardMode);
        return width;
    };
    
    for (int row = 0; row < rows; ++row)
    {
        int col = 0;
        while (col < cols)
        {
            const int idx = row * cols + col;
            const TileInfo& tile = gameData.GetTileInfo(levelInfo[idx]);

            if (tile.builder == TileBuilder::Ground)
            {
                col += mergeGround(row, col);
                continue;
            }

            if (tile.builder == TileBuilder::Platform)
            {
                col += mergePlatform(row, col);
                continue;
            }

            auto it = m_Handlers.find(tile.builder);
            if (it != m_Handlers.end())
                col += it->second(world, row, col + colOffset, tile);
            else
                ++col;
        }
    }

    // 3) Link balance lift pairs
    const auto findBalanceLift = [&](const sf::Vector2i& cell) -> BalanceLift*
    {
        const auto it = createdPlatforms.find(cell);
        return it != createdPlatforms.end() ? it->second->GetComponent<BalanceLift>() : nullptr;
    };

    for (const BalanceLiftInfo& balanceLift : balanceLifts)
    {
        BalanceLift* leftLift = findBalanceLift(balanceLift.left);
        BalanceLift* rightLift = findBalanceLift(balanceLift.right);
        if (leftLift != nullptr && rightLift != nullptr)
            leftLift->LinkPartner(rightLift);
    }

    for (const FireBarInfo& fireBar : fireBars)
        (void)SpawnFireBar(world, fireBar, colOffset);

    if (theme == AreaTheme::Water)
        CreateWaterCurrents(world, levelInfo, rows, cols, colOffset);
    
    m_LastGameObjectsCreated.clear();
    return world;
}

const diji::GameObject* superMarioBros::WorldBuilder::SpawnFireBar(const diji::GameObject* world, const FireBarInfo& fireBarInfo, const int colOffset)
{
    const int col = fireBarInfo.cell.x + colOffset;
    const int row = fireBarInfo.cell.y;
    const float left = static_cast<float>(col) * GetWorldData().tileSize;
    const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
    const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

    const FireBarData& fireBarData = GameData::GetInstance().GetFireBarData();

    auto fireBar = std::make_unique<diji::GameObject>();
    fireBar->SetObjectPosition(center);
    auto* fireBarComp = fireBar->AddComponent<FireBar>(fireBarInfo.isClockwise, fireBarInfo.isFast);
    const auto fireBarObject = diji::SceneManager::GetInstance().SpawnGameObject("FireBar", std::move(fireBar), center);
    AttachToWorldObject(world, fireBarObject);

    const int segmentCount = fireBarInfo.isLong ? fireBarData.longSegmentCount : fireBarData.segmentCount;
    for (int index = 0; index < segmentCount; ++index)
    {
        auto segment = std::make_unique<diji::GameObject>();
        segment->SetObjectPosition(center);
        segment->AddComponent<diji::SpriteRenderComponent>(fireBarData.spritePath, fireBarData.frameSize, fireBarData.frameCount, fireBarData.frameDuration);
        segment->SetRenderLayer(GetWorldData().fireBarRenderLayer);
        const auto segmentObject = diji::SceneManager::GetInstance().SpawnGameObject("FireBarSegment", std::move(segment), center);
        segmentObject->AttachToObject(fireBarObject, true);
        fireBarComp->AddSegment(segmentObject->GetRootComponent());
    }

    return fireBarObject;
}

void superMarioBros::WorldBuilder::CreateWaterCurrents(const diji::GameObject* world, const std::vector<TileId>& levelInfo, const int rows, const int cols, const int colOffset)
{
    const GameData& gameData = GameData::GetInstance();
    const auto isGround = [&](const int row, const int col) -> bool
    {
        return gameData.GetTileInfo(levelInfo[row * cols + col]).builder == TileBuilder::Ground;
    };

    int floorRow = -1;
    for (int row = rows - 1; row >= 0 && floorRow < 0; --row)
    {
        for (int col = 0; col < cols; ++col)
        {
            if (isGround(row, col))
            {
                floorRow = row;
                break;
            }
        }
    }

    if (floorRow < 0)
        return;

    const float tileSize = GetWorldData().tileSize;
    const float edgeMargin = gameData.GetPlayerData().swim.currentEdgeMargin;
    int col = 0;
    while (col < cols)
    {
        if (isGround(floorRow, col))
        {
            ++col;
            continue;
        }

        const int startCol = col;
        while (col < cols && isGround(floorRow, col) == false)
            ++col;

        const float leftX = static_cast<float>(startCol + colOffset) * tileSize - edgeMargin;
        const float rightX = static_cast<float>(col + colOffset) * tileSize + edgeMargin;
        const sf::Vector2f center = { (leftX + rightX) * 0.5f, static_cast<float>(floorRow) * tileSize };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<WaterCurrent>(leftX, rightX);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("waterCurrent", std::move(go), center);
        AttachToWorldObject(world, object);
    }
}

std::vector<const diji::GameObject*> superMarioBros::WorldBuilder::CreateTileObject(const diji::GameObject* world, const int row, const int col, const TileId tile, const AreaTheme theme, const std::string& bowserDisguise, const bool isHardMode, const BowserAttack bowserAttack)
{
    m_LastGameObjectsCreated.clear();
    m_CurrentTheme = theme;
    m_CurrentBowserDisguise = bowserDisguise;
    m_IsCurrentMapHardMode = isHardMode;
    m_CurrentBowserAttack = bowserAttack;

    const TileInfo& tileInfo = GameData::GetInstance().GetTileInfo(tile);
    const auto it = m_Handlers.find(tileInfo.builder);
    if (it == m_Handlers.end())
        return {};  // throw error?

    (void)it->second(world, row, col, tileInfo);
    return m_LastGameObjectsCreated;
}

const diji::GameObject* superMarioBros::WorldBuilder::CreatePlatform(const diji::GameObject* world, const int row, const int col, const int width, const PlatformInfo* platformInfo, const TileId tileId, const bool isHardMode)
{
    const PlatformData& platformData = GameData::GetInstance().GetPlatformData();
    const TileInfo& tileInfo = GameData::GetInstance().GetTileInfo(tileId);
    const float tileSize = GetWorldData().tileSize;
    const bool isShiftedBalanceLift = isHardMode && tileInfo.platformBehaviour == PlatformBehaviour::Balance;
    const float left = static_cast<float>(col) * tileSize + (isShiftedBalanceLift ? platformData.hardModeBalanceOffsetX : 0.0f);
    const float top = static_cast<float>(row) * tileSize;
    const float widthInTiles = tileInfo.platformWidth > 0.0f ? tileInfo.platformWidth : static_cast<float>(width);
    const sf::Vector2f size = { widthInTiles * tileSize, platformData.height };
    const sf::Vector2f center = { left + size.x * 0.5f, top + size.y * 0.5f };
    const bool isMovingBehaviour = tileInfo.platformBehaviour == PlatformBehaviour::Moving;
    const diji::Directions direction = platformInfo != nullptr && isMovingBehaviour ? platformInfo->direction : diji::Directions::None;

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, size);

    const auto collider = go->GetComponent<diji::Collider>();
    collider->SetTag("platform");

    if (isMovingBehaviour && direction == diji::Directions::None)
    {
        collider->SetStatic(true);
    }
    else
    {
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->SetCanSleep(false);
    }

    switch (tileInfo.platformBehaviour)
    {
    case PlatformBehaviour::Drop:
        go->AddComponent<DropLift>();
        break;
    case PlatformBehaviour::Balance:
        go->AddComponent<BalanceLift>();
        break;
    case PlatformBehaviour::Moving:
        if (direction != diji::Directions::None)
            go->AddComponent<MovingPlatform>(direction, platformInfo->range, tileInfo.waitsForRider);
        break;
    }

    const auto platform = diji::SceneManager::GetInstance().SpawnGameObject("E_platform", std::move(go), center);
    AttachToWorldObject(world, platform);

    if (tileInfo.drawsRope && direction != diji::Directions::None)
        platform->GetComponent<MovingPlatform>()->SetRope(SpawnPlatformRope(center.x));

    if (tileInfo.platformBehaviour == PlatformBehaviour::Balance)
        platform->GetComponent<BalanceLift>()->SetRope(SpawnBalanceRope(center.x));

    const auto spawnSegment = [&](const sf::Vector2f& segmentCenter, const float segmentWidth)
    {
        auto segment = std::make_unique<diji::GameObject>();
        segment->SetObjectPosition(segmentCenter);
        segment->AddComponent<diji::SpriteRenderComponent>(platformData.spritePath, sf::Vector2i{ static_cast<int>(segmentWidth), static_cast<int>(platformData.height) }, 1, 0.0f);

        const auto SpriteRenderComp = segment->GetComponent<diji::SpriteRenderComponent>();
        SpriteRenderComp->SetLooping(false);
        SpriteRenderComp->SkipStart();
        SpriteRenderComp->SetStartingFrameX(tileInfo.platformSkin);
        SpriteRenderComp->SetStartingFrameY(tileInfo.platformFrameRow);
        SpriteRenderComp->UpdateFrame();

        const auto segmentObject = diji::SceneManager::GetInstance().SpawnGameObject("E_platformSegment", std::move(segment), segmentCenter);
        segmentObject->AttachToObject(platform, true);
    };

    if (tileInfo.platformWidth > 0.0f)
    {
        spawnSegment(center, size.x);
        return platform;
    }

    for (int segmentIndex = 0; segmentIndex < width; ++segmentIndex)
        spawnSegment(sf::Vector2f{ left + (static_cast<float>(segmentIndex) + 0.5f) * tileSize, center.y }, tileSize);

    return platform;
}

const diji::GameObject* superMarioBros::WorldBuilder::SpawnPlatformRope(const float centerX)
{
    const PlatformData& platformData = GameData::GetInstance().GetPlatformData();
    const float tileSize = GetWorldData().tileSize;
    const sf::Vector2f ropePosition{ centerX, 0.0f };

    const auto rope = diji::SceneManager::GetInstance().SpawnGameObject("E_platformRope", std::make_unique<diji::GameObject>(), ropePosition);
    for (int row = 0; row < GetWorldData().maxLevelHeight; ++row)
    {
        const sf::Vector2f pieceCenter{ centerX, (static_cast<float>(row) + 0.5f) * tileSize };

        auto piece = std::make_unique<diji::GameObject>();
        piece->SetObjectPosition(pieceCenter);
        auto* pieceSprite = piece->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(platformData.ropeTexture, m_CurrentTheme),sf::Vector2i{ static_cast<int>(tileSize), static_cast<int>(tileSize) }, 1, 0.0f);
        pieceSprite->SetLooping(false);
        pieceSprite->SkipStart();
        pieceSprite->UpdateFrame();
        piece->SetRenderLayer(platformData.ropeRenderLayer);

        const diji::GameObject* pieceObject = diji::SceneManager::GetInstance().SpawnGameObject("E_platformRopePiece", std::move(piece), pieceCenter);
        pieceObject->AttachToObject(rope, true);
    }

    return rope;
}

const diji::GameObject* superMarioBros::WorldBuilder::SpawnBalanceRope(const float centerX)
{
    const PlatformData& platformData = GameData::GetInstance().GetPlatformData();
    const sf::Vector2f ropePosition{ centerX, platformData.balanceRopeTop };
    const std::string ropeTexture = GetThemedTexture(platformData.ropeTexture, m_CurrentTheme);
    diji::ResourceManager::GetInstance().SetTextureRepeated(ropeTexture, true);

    auto rope = std::make_unique<diji::GameObject>();
    rope->SetObjectPosition(ropePosition);
    auto* ropeSprite = rope->AddComponent<diji::SpriteRenderComponent>(ropeTexture, sf::Vector2i{ static_cast<int>(GetWorldData().tileSize), 0 }, 1, 0.0f);
    ropeSprite->SetLooping(false);
    ropeSprite->SkipStart();
    ropeSprite->UpdateFrame();
    rope->SetRenderLayer(platformData.ropeRenderLayer);

    return diji::SceneManager::GetInstance().SpawnGameObject("E_balanceRope", std::move(rope), ropePosition);
}

void superMarioBros::WorldBuilder::AttachToWorldObject(const diji::GameObject* world, const diji::GameObject* object)
{
    object->AttachToObject(world, true);
    m_LastGameObjectsCreated.push_back(object);
}

const superMarioBros::WorldData& superMarioBros::WorldBuilder::GetWorldData()
{
    return GameData::GetInstance().GetWorldData();
}

std::string superMarioBros::WorldBuilder::GetThemedTexture(const std::string& texturePath, const AreaTheme theme)
{
    const GameData& gameData = GameData::GetInstance();
    std::string themedTexturePath = texturePath + "@" + LevelData::AreaThemeToString(theme);

    const ColourSwaps* textureColourSwaps = gameData.FindColourSwaps(texturePath, theme);
    const CellColourSwaps* cellColourSwaps = gameData.FindCellColourSwaps(texturePath, theme);
    const std::vector<CellCopy>* cellCopies = gameData.FindCellCopies(texturePath, theme);
    if (cellColourSwaps == nullptr && cellCopies == nullptr)
    {
        if (textureColourSwaps == nullptr)
            return texturePath;

        diji::ResourceManager::GetInstance().CreateRecolouredTexture(texturePath, themedTexturePath, *textureColourSwaps);
        return themedTexturePath;
    }

    const int cellSize = static_cast<int>(GetWorldData().tileSize);
    const sf::Vector2i cellArea{ cellSize, cellSize };

    std::vector<diji::ImagePatch> patches;
    if (cellCopies != nullptr)
    {
        for (const auto& [cell, sourceTexture, sourceCell] : *cellCopies)
            patches.push_back(diji::ImagePatch{ .sourceFile = sourceTexture, .sourceArea = sf::IntRect{ sourceCell * cellSize, cellArea }, .destination = sf::Vector2u{ cell * cellSize } });
    }

    std::vector<diji::ColourSwapRegion> regions;
    if (textureColourSwaps != nullptr)
        regions.push_back(diji::ColourSwapRegion{ .area = sf::IntRect{ sf::Vector2i{ 0, 0 }, sf::Vector2i{ std::numeric_limits<int>::max(), std::numeric_limits<int>::max() } }, .colourSwaps = *textureColourSwaps });

    if (cellColourSwaps != nullptr)
    {
        for (const auto& [cell, colourSwaps] : *cellColourSwaps)
            regions.push_back(diji::ColourSwapRegion{ .area = sf::IntRect{ cell * cellSize, cellArea }, .colourSwaps = colourSwaps });
    }

    diji::ResourceManager::GetInstance().CreateRecolouredTexture(texturePath, themedTexturePath, patches, regions);
    return themedTexturePath;
}

std::unique_ptr<diji::GameObject> superMarioBros::WorldBuilder::CreateCheepCheep(const sf::Vector2f& center, const bool isRed)
{
    const CheepCheepData& cheepCheepData = GameData::GetInstance().GetCheepCheepData();
    std::string texture = cheepCheepData.texture;
    if (isRed == false)
    {
        texture += "@grey";
        diji::ResourceManager::GetInstance().CreateRecolouredTexture(cheepCheepData.texture, texture, cheepCheepData.greyColourSwaps);
    }

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::SpriteRenderComponent>(texture, cheepCheepData.frameSize, cheepCheepData.frameCount, cheepCheepData.frameTime);
    go->SetRenderLayer(GetWorldData().enemyRenderLayer);
    AddSwimmingEnemyCollider(go.get(), cheepCheepData.hitbox, cheepCheepData.hitboxOffsetY);
    go->AddComponent<CheepCheep>(isRed);
    return go;
}

std::unique_ptr<diji::GameObject> superMarioBros::WorldBuilder::CreateFlyingCheepCheep(const sf::Vector2f& center, const float horizontalSpeed)
{
    const CheepCheepData& cheepCheepData = GameData::GetInstance().GetCheepCheepData();

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::SpriteRenderComponent>(cheepCheepData.texture, cheepCheepData.frameSize, cheepCheepData.frameCount, cheepCheepData.frameTime);
    go->SetRenderLayer(GetWorldData().enemyRenderLayer);
    AddSwimmingEnemyCollider(go.get(), cheepCheepData.hitbox, cheepCheepData.hitboxOffsetY);
    go->AddComponent<FlyingCheepCheep>(horizontalSpeed);
    return go;
}

void superMarioBros::WorldBuilder::SpawnBowserFire(const sf::Vector2f& position, const float targetY, const float speed)
{
    const BowserData& bowserData = GameData::GetInstance().GetBowserData();

    auto fire = std::make_unique<diji::GameObject>();
    fire->SetObjectPosition(position);
    fire->AddComponent<diji::SpriteRenderComponent>(bowserData.fireTexture, bowserData.fireFrameSize, bowserData.fireFrameCount, bowserData.fireFrameDuration);
    fire->AddComponent<BowserFire>(targetY, speed);
    fire->SetRenderLayer(GetWorldData().enemyRenderLayer);

    const diji::GameObject* fireObject = diji::SceneManager::GetInstance().SpawnGameObject("bowserFire", std::move(fire), position);
    if (const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject())
        fireObject->AttachToObject(world, true);
}

superMarioBros::BulletBill* superMarioBros::WorldBuilder::SpawnBulletBill(const sf::Vector2f& position, const float horizontalSpeed)
{
    const BulletBillData& bulletBillData = GameData::GetInstance().GetBulletBillData();

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(position);
    go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture(bulletBillData.texture, GameManager::GetInstance().GetCurrentTheme()), bulletBillData.frameSize, 1, 0.0f);
    go->SetRenderLayer(GetWorldData().enemyRenderLayer);
    AddSwimmingEnemyCollider(go.get(), bulletBillData.hitbox, bulletBillData.hitboxOffsetY);
    go->AddComponent<BulletBill>(horizontalSpeed);
    BulletBill* bulletBill = go->GetComponent<BulletBill>();

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("bulletBill", std::move(go), position);
    GameManager::GetInstance().AttachToWorldObject(object);
    return bulletBill;
}

superMarioBros::Hammer* superMarioBros::WorldBuilder::SpawnHammer(const sf::Vector2f& position)
{
    const HammerBroData& hammerBroData = GameData::GetInstance().GetHammerBroData();

    auto hammer = std::make_unique<diji::GameObject>();
    hammer->SetObjectPosition(position);
    hammer->AddComponent<diji::SpriteRenderComponent>(hammerBroData.hammerTexture, hammerBroData.hammerFrameSize, hammerBroData.hammerFrameCount, hammerBroData.hammerFrameTime);
    hammer->AddComponent<Hammer>();
    hammer->SetRenderLayer(GetWorldData().enemyRenderLayer);
    Hammer* hammerComp = hammer->GetComponent<Hammer>();

    const diji::GameObject* hammerObject = diji::SceneManager::GetInstance().SpawnGameObject("hammer", std::move(hammer), position);
    if (const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject())
        hammerObject->AttachToObject(world, true);

    return hammerComp;
}

superMarioBros::Spiny* superMarioBros::WorldBuilder::SpawnSpinyEgg(const sf::Vector2f& center)
{
    auto go = CreateSpiny(center, true);
    Spiny* spiny = go->GetComponent<Spiny>();
    const diji::Collider* collider = go->GetComponent<diji::Collider>();

    const auto& sceneManager = diji::SceneManager::GetInstance();
    if (const diji::GameObject* player = sceneManager.GetGameObject("X_PlayerChar"))
        player->GetComponent<diji::Collider>()->OverlapCollider(collider);

    for (diji::Collider* enemyCollider : GameManager::GetInstance().GetEnemyColliders())
    {
        const KoopaTroopa* koopa = enemyCollider->GetParent()->GetComponent<KoopaTroopa>();
        if (koopa != nullptr && koopa->IsMovingShell())
            enemyCollider->OverlapCollider(collider);
    }

    const diji::GameObject* object = sceneManager.SpawnGameObject("spinyEgg", std::move(go), center);
    GameManager::GetInstance().AttachToWorldObject(object);
    return spiny;
}

diji::Collider* superMarioBros::WorldBuilder::AddSwimmingEnemyCollider(diji::GameObject* enemy, const sf::Vector2f& originalHitboxSize, const float offsetY)
{
    enemy->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, originalHitboxSize * GetWorldData().nesPixelSize);

    const auto collider = enemy->GetComponent<diji::Collider>();
    collider->SetColliderOffset(sf::Vector2f{ 0.0f, offsetY });
    collider->SetIsMoveable(false);
    collider->SetCanSleep(false);
    collider->SetAffectedByGravity(false);
    collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    collider->SetTag("enemy");
    return collider;
}

std::unique_ptr<diji::GameObject> superMarioBros::WorldBuilder::CreateSpiny(const sf::Vector2f& center, const bool isEgg)
{
    const SpinyData& spinyData = GameData::GetInstance().GetSpinyData();

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::SpriteRenderComponent>(spinyData.texture, spinyData.frameSize, spinyData.frameCount, spinyData.frameTime);
    go->SetRenderLayer(GetWorldData().enemyRenderLayer);
    AddEnemyCollider(go.get(), spinyData.hitbox, static_cast<float>(spinyData.frameSize.y));
    go->AddComponent<Spiny>(isEgg);

    const auto collider = go->GetComponent<diji::Collider>();
    collider->SetRestitution(0.0f);
    collider->SetMass(spinyData.mass);
    collider->SetStaticFriction(spinyData.staticFriction);
    collider->SetKineticFriction(spinyData.kineticFriction);
    collider->SetMaxVelocity(spinyData.maxVelocity);
    collider->SetGenerateHitEvents(true);
    collider->SetAffectedByGravity(isEgg == false);
    collider->SetTag("spiny");

    GameManager::GetInstance().AddEnemyCollider(collider);
    return go;
}

void superMarioBros::WorldBuilder::AddEnemyCollider(diji::GameObject* enemy, const sf::Vector2f& originalHitboxSize, const float spriteHeight)
{
    const sf::Vector2f hitboxSize = originalHitboxSize * GetWorldData().nesPixelSize;

    enemy->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, hitboxSize);
    enemy->GetComponent<diji::Collider>()->SetColliderOffset(sf::Vector2f{ 0.0f, (spriteHeight - hitboxSize.y) * 0.5f });
    // enemy->AddComponent<diji::ShapeRender>(true);
}

void superMarioBros::WorldBuilder::SpawnForegroundTile(const diji::GameObject* world, const int row, const int col, const sf::Vector2i& atlasPos)
{
    const float left = static_cast<float>(col) * GetWorldData().tileSize;
    const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
    const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::SpriteRenderComponent>(GetThemedTexture("graphics/tiles_sheet.png", m_CurrentTheme), sf::Vector2i{50,50}, 1, 0.05f);
    go->SetRenderLayer(5);

    const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
    spr->SetFrameSize(sf::Vector2i{50,50});
    spr->SetStartingFrame(atlasPos.x, atlasPos.y);
    spr->SetTotalAnimationFrames(1);
    spr->SetFrameDuration(0.01f);
    spr->SetLooping(false);
    spr->Pause();
    spr->SetCurrentAnimationFrame(0);
    spr->UpdateFrame();
    spr->SkipStart();

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("ZZ_foregroundTexture", std::move(go), center);
    AttachToWorldObject(world, object);
}

void superMarioBros::WorldBuilder::SpawnVerticalPipeOverlay(const diji::GameObject* world, const int row, const int col)
{
    SpawnForegroundTile(world, row, col, sf::Vector2i{ 1, 0 });
    SpawnForegroundTile(world, row, col + 1, sf::Vector2i{ 2, 0 });
    SpawnForegroundTile(world, row + 1, col, sf::Vector2i{ 1, 1 });
    SpawnForegroundTile(world, row + 1, col + 1, sf::Vector2i{ 2, 1 });
}

void superMarioBros::WorldBuilder::SpawnCastleEndingCharacter(const diji::GameObject* world, const int row, const int col, const std::string& texture, const std::string& objectName)
{
    const float tileSize = GetWorldData().tileSize;
    const float height = static_cast<float>(diji::ResourceManager::GetInstance().LoadTexture(texture).GetSize().y);
    const sf::Vector2f center = { static_cast<float>(col) * tileSize + tileSize * 0.5f, static_cast<float>(row + 1) * tileSize - height * 0.5f };

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::TextureComp>(texture);
    go->AddComponent<diji::Render>();

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject(objectName, std::move(go), center);
    AttachToWorldObject(world, object);
}

void superMarioBros::WorldBuilder::SpawnSidePipeOverlay(const diji::GameObject* world, const sf::Vector2i& cell, const std::vector<TileId>& levelInfo, const int cols, const int colOffset)
{
    // ReSharper disable once CppTooWideScope
    constexpr int SIDE_PIPE_WIDTH = 3;
    constexpr int SIDE_PIPE_HEIGHT = 2;

    const GameData& gameData = GameData::GetInstance();
    const int rows = static_cast<int>(levelInfo.size()) / cols;
    for (int row = cell.y; row < std::min(cell.y + SIDE_PIPE_HEIGHT, rows); ++row)
    {
        for (int col = cell.x; col < std::min(cell.x + SIDE_PIPE_WIDTH, cols); ++col)
        {
            const TileInfo* tile = gameData.FindTileInfo(levelInfo[(row * cols + col)]);
            if (tile == nullptr || tile->builder != TileBuilder::Ground)
                continue;

            SpawnForegroundTile(world, row, col + colOffset, tile->backgroundCell);
        }
    }
}

void superMarioBros::WorldBuilder::SpawnBonusAreaTrigger(const diji::GameObject* world, const sf::Vector2f& center, const sf::Vector2f& size, const diji::Directions entranceDirection, const std::string& targetMap, const std::string& targetLevel)
{
    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, size);
    go->AddComponent<BonusArea>(entranceDirection, targetMap, targetLevel);

    const auto collider = go->GetComponent<diji::Collider>();
    collider->SetIsMoveable(false);
    collider->SetStatic(true);
    collider->SetTag("bonusArea");
    collider->SetAffectedByGravity(false);
    collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_bonusAreaPipe", std::move(go), center);
    AttachToWorldObject(world, object);
}

void superMarioBros::WorldBuilder::SpawnWarpZoneText(const diji::GameObject* world, const std::string& text, const sf::Vector2f& position, const int activationMilestone, const bool isVisibleOnSpawn)
{
    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(position);
    go->AddComponent<diji::TextComp>(text, "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    go->GetComponent<diji::TextComp>()->GetText().setCharacterSize(GameData::GetInstance().GetHudData().warpZoneTextSize);
    go->AddComponent<diji::Render>();
    if (isVisibleOnSpawn == false)
    {
        go->AddComponent<WarpZoneText>();
        go->GetComponent<WarpZoneText>()->SetActivationMilestone(activationMilestone);
        go->SetActive(false);
    }

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_warpZoneText", std::move(go), position);
    AttachToWorldObject(world, object);
}
