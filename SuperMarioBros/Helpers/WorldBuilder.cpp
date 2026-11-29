#include "WorldBuilder.h"
#include "Engine/Collision/CollisionShape.h"
#include "Engine/Collision/Collider.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/ShapeRender.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "../Components/Blocks/SharedBehaviour/PowerUpBlock.h"
#include "../Components/Blocks/UniqueBehaviour/BreakableBlock.h"
#include "../Components/Blocks/UniqueBehaviour/MultiCoinBlock.h"
#include "../Components/Enemies/GoombaAI.h"
#include "../Components/Blocks/SharedBehaviour/StarBlock.h"
#include "../Components/Blocks/SharedBehaviour/OneUpBrick.h"
#include "../Components/Other/LevelObjects/Flag.h"
#include "../Components/Blocks/HiddenBlock/OneUpBlock.h"
#include "../Components/Enemies/KoopaTroopa.h"
#include "../Components/Enemies/PiranhaPlant.h"
#include "../Components/Other/LevelObjects/CastleFlag.h"
#include "../Components/Other/LevelObjects/CheckPoint.h"
#include "../Components/Other/Coins/StaticCoin.h"
#include "../Components/Blocks/BaseBlock.h"
#include "../Components/Other/LevelObjects/BonusArea.h"
#include "../Singletons/GameData.h"
#include "../Singletons/GameManager.h"
#include "../Singletons/LevelEditorManager.h"
#include "../Core/GameState.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/Helpers.h"

#include <algorithm>
#include <functional>
#include <string>
#include <memory>

void superMarioBros::WorldBuilder::Init()
{
    // 1) Create Ground
    m_Handlers['1'] = m_Handlers['2'] = m_Handlers['3'] = m_Handlers['4'] =
    m_Handlers['5'] = m_Handlers['6'] = m_Handlers['7'] = m_Handlers['8'] =
    m_Handlers['9'] = m_Handlers['a'] = m_Handlers['b'] = m_Handlers['c'] = 
    m_Handlers['w'] = m_Handlers['G'] = 
    [](const diji::GameObject* world, const int row, const int col, char) -> int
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
        // go->AddComponent<diji::ShapeRender>();

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("WorldCollider", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };
    
    // 2) Lucky block: e,x,y
    m_Handlers['e'] = m_Handlers['x'] = m_Handlers['y'] =
    [](const diji::GameObject* world, const int row, const int col, const char tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>("graphics/luckyBlock.png", sf::Vector2i{50,50}, 6, 0.135f);
        go->GetComponent<diji::SpriteRenderComponent>()->SetStartingFrameX(1);
        go->GetComponent<diji::SpriteRenderComponent>()->SetUseGlobalClock(true);
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{50,50});

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("luckyBlock");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();

        if (tile == 'e') go->AddComponent<BaseBlock>(BaseBlock::ItemSpawnType::Coin);
        else if (tile == 'y') go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::StarPowerUp);
        else if (tile == 'x') go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::PowerUp);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_luckyBlock", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };
    
    // 3) Breakable / special blocks: d,f,i,n,t,u,v
    m_Handlers['d'] = m_Handlers['f'] = m_Handlers['i'] = m_Handlers['n'] =
    m_Handlers['t'] = m_Handlers['u'] = m_Handlers['v'] = m_Handlers['H'] =
    m_Handlers['z'] = m_Handlers['I'] = m_Handlers['J'] = m_Handlers['K'] =
    [](const diji::GameObject* world, const int row, const int col, const char tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>("graphics/breakableBlock.png", sf::Vector2i{50,50}, 1, 0.0f); // todo: replace with new skin
        go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{50,50});

        const auto spr = go->GetComponent<diji::SpriteRenderComponent>();
        spr->SetStartingFrameX(1);
        if (tile == 'H' || tile == 'z' || tile == 'u' || tile == 'I' || tile == 'K')
            spr->SetStartingFrameY(1);
        spr->SetLooping(false);
        spr->SkipStart();
        spr->UpdateFrame();

        const auto collider = go->GetComponent<diji::Collider>();
        collider->SetTag("breakBlock");
        collider->SetAffectedByGravity(false);
        collider->SetIsMoveable(false);
        collider->QueueSleep();

        if (tile == 'd' || tile == 'H')
            go->AddComponent<BreakableBlock>(BaseBlock::ItemSpawnType::None);
        else if (tile == 'i' || tile == 'u')
            go->AddComponent<StarBlock>(BaseBlock::ItemSpawnType::StarPowerUp);
        else if (tile == 'f' || tile == 'z')
            go->AddComponent<MultiCoinBlock>(BaseBlock::ItemSpawnType::Coin);
        else if (tile == 'n')
        {
            collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
            collider->SetTag("HiddenBlock");
            go->AddComponent<OneUpBlock>(BaseBlock::ItemSpawnType::OneUpMushroom);
        }
        else if (tile == 't')
        {
            go->AddComponent<HiddenBlock>(BaseBlock::ItemSpawnType::None);
            collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
            collider->SetTag("HiddenBlock");
        }
        else if (tile == 'v' || tile == 'I')
            go->AddComponent<PowerUpBlock>(BaseBlock::ItemSpawnType::PowerUp);
        else if (tile == 'J' || tile == 'K')
            go->AddComponent<OneUpBrick>(BaseBlock::ItemSpawnType::OneUpMushroom);

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_breakableBlock", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 4) Goomba: g/h
    m_Handlers['g'] = m_Handlers['h'] =
    [](const diji::GameObject* world, const int row, const int col, const char tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>("graphics/goomba.png", sf::Vector2i{50,50}, 2, 0.15f);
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

        if (tile == 'h')
        {
            center.x += 25.0f;
            go->GetComponent<GoombaAI>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance - 1);
        }

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_Goomba", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 5) Flag pole
    m_Handlers['k'] = [](const diji::GameObject* world, const int row, const int col, char) -> int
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
        poleTop->AddComponent<diji::TextureComp>("graphics/poleTop.png");
        poleTop->AddComponent<diji::Render>();
        const auto object3 = diji::SceneManager::GetInstance().SpawnGameObject("E_poleTop", std::move(poleTop), center - sf::Vector2f{ 0.0f, 75.0f });
        AttachToWorldObject(world, object3);

        return 1;
    };

    // 6) Castle l/m
    m_Handlers['l'] = m_Handlers['m'] = [](const diji::GameObject* world, const int row, const int col, char ) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f - 100.0f };

        auto castle = std::make_unique<diji::GameObject>();
        castle->SetObjectPosition(center);
        castle->AddComponent<diji::TextureComp>("graphics/smallCastle.png");
        castle->AddComponent<diji::Render>();
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("D_castle", std::move(castle), center);
        AttachToWorldObject(world, object);

        auto castleFlag = std::make_unique<diji::GameObject>();
        castleFlag->SetObjectPosition(center + sf::Vector2f{0.0f, -75.0f});
        castleFlag->AddComponent<diji::TextureComp>("graphics/castleFlag.png");
        castleFlag->AddComponent<diji::Render>();
        castleFlag->AddComponent<CastleFlag>();
        castleFlag->SetRenderLayer(-1);
        const auto object2 = diji::SceneManager::GetInstance().SpawnGameObject("C_castleFlag", std::move(castleFlag), center + sf::Vector2f{0.0f, -75.0f});
        AttachToWorldObject(world, object2);

        return 1;
    };

    // 7) Koopa o/p, Red Koopa L/M
    m_Handlers['o'] = m_Handlers['p'] = m_Handlers['L'] = m_Handlers['M'] = [](const diji::GameObject* world, const int row, const int col, const char tile) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        const bool isRedKoopa = tile == 'L' || tile == 'M';
        go->AddComponent<diji::SpriteRenderComponent>(isRedKoopa ? "graphics/koopaTroopaRed.png" : "graphics/koopaTroopa.png", sf::Vector2i{50,75}, 2, 0.15f);
        const KoopaData& koopaData = GameData::GetInstance().GetKoopaData();
        AddEnemyCollider(go.get(), koopaData.hitbox, 75.0f);
        go->AddComponent<KoopaTroopa>(isRedKoopa);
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

        if (tile == 'p' || tile == 'M')
        {
            center.x += 25.0f;
            go->GetComponent<KoopaTroopa>()->SetActivationMilestone(col - GetWorldData().enemyActivationDistance - 1);
        }

        GameManager::GetInstance().AddEnemyCollider(colComp);
        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_Koopa", std::move(go), center);
        AttachToWorldObject(world, object);
        return 1;
    };

    // 8) Foreground tiles
    m_Handlers['A'] = m_Handlers['B'] = m_Handlers['C'] =
    m_Handlers['D'] = m_Handlers['E'] = m_Handlers['F'] =
    [](const diji::GameObject* world, const int row, const int col, const char tile) -> int
    {
        int x = 0, y = 0;
        switch (tile)
        {
            case 'D': x = 0; y = 2; break;
            case 'E': x = 1; y = 2; break;
            case 'F': x = 2; y = 2; break;
            case 'A': x = 0; y = 3; break;
            case 'B': x = 1; y = 3; break;
            case 'C': x = 2; y = 3; break;
            default: break;
        }

        SpawnForegroundTile(world, row, col, sf::Vector2i{ x, y });
        return 1;
    };

    // 9) Static coin q
    m_Handlers['q'] = [](const diji::GameObject* world, const int row, const int col, char) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

        auto go = std::make_unique<diji::GameObject>();
        go->SetObjectPosition(center);
        go->AddComponent<diji::SpriteRenderComponent>("graphics/staticCoin.png", sf::Vector2i{50,50}, 6, 0.135f);
        go->GetComponent<diji::SpriteRenderComponent>()->SetUseGlobalClock(true);
        go->SetRenderLayer(1);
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

    // 10) Checkpoint r
    m_Handlers['r'] = [](const diji::GameObject* world, const int row, const int col, char) -> int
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

    // 11) Piranha plant s
    m_Handlers['s'] = [](const diji::GameObject* world, const int row, const int col, char) -> int
    {
        const float left = static_cast<float>(col) * GetWorldData().tileSize;
        const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
        const sf::Vector2f center = { left + 50.0f, bottom + 45.0f };

        auto plant = std::make_unique<diji::GameObject>();
        plant->SetObjectPosition(center);
        plant->AddComponent<diji::SpriteRenderComponent>("graphics/piranhaPlant.png", sf::Vector2i{50,75}, 2, 0.135f);
        const PiranhaPlantData& piranhaPlantData = GameData::GetInstance().GetPiranhaPlantData();
        AddEnemyCollider(plant.get(), piranhaPlantData.hitbox, 75.0f, piranhaPlantData.heightScale);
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
}

void superMarioBros::WorldBuilder::SpawnWarpEntrance(const diji::GameObject* world, const sf::Vector2i& cell, const diji::Directions direction, const int colOffset)
{
    const int row = cell.y;
    const int col = cell.x + colOffset;

    switch (direction)
    {
    case diji::Directions::Down:
    {
        SpawnVerticalPipeOverlay(world, row, col);

        const sf::Vector2f center = { static_cast<float>(col + 1) * GetWorldData().tileSize, static_cast<float>(row) * GetWorldData().tileSize - 10.0f };
        SpawnBonusAreaTrigger(world, center, sf::Vector2f{ GetWorldData().tileSize * 2.0f * 0.8f, 20.0f }, direction);
        break;
    }
    case diji::Directions::Right:
    {
        SpawnForegroundTile(world, row, col, sf::Vector2i{ 0, 2 });
        SpawnForegroundTile(world, row, col + 1, sf::Vector2i{ 1, 2 });
        SpawnForegroundTile(world, row, col + 2, sf::Vector2i{ 2, 2 });
        SpawnForegroundTile(world, row + 1, col, sf::Vector2i{ 0, 3 });
        SpawnForegroundTile(world, row + 1, col + 1, sf::Vector2i{ 1, 3 });
        SpawnForegroundTile(world, row + 1, col + 2, sf::Vector2i{ 2, 3 });

        const sf::Vector2f center = { static_cast<float>(col) * GetWorldData().tileSize - 10.0f, static_cast<float>(row + 1) * GetWorldData().tileSize };
        SpawnBonusAreaTrigger(world, center, sf::Vector2f{ 20.0f, GetWorldData().tileSize * 2.0f }, direction);
        break;
    }
    case diji::Directions::Left:
    case diji::Directions::Up:
    case diji::Directions::None:
        throw std::runtime_error("Warp entrance direction is not supported yet.");
    }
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

diji::GameObject* superMarioBros::WorldBuilder::CreateWorld(const std::vector<char>& levelInfo, const int& rows, const int& cols, const int colOffset)
{
    Init();
    const auto world = diji::SceneManager::GetInstance().SpawnGameObject("WorldLevel", std::make_unique<diji::GameObject>(), sf::Vector2f{ 0.0f, 0.0f });
    const std::string specialTiles = std::string{ "0edxyfghijklmnopqrstuvzABCDEFHIJKLM" } + GetWorldData().groundMergeStopTiles; //todo: consider inverting this system

    auto attachToWorldObject = [&](const diji::GameObject* object) -> void
    {
        object->AttachToObject(world, true);
    };
    
    // 1) Create Ground
    m_Handlers['#'] = [&](const diji::GameObject*, const int row, const int col, char) -> int
    {
        const int startC = col;
        int c = col;
        while (c < cols && levelInfo[row * cols + c] != '0' && GetWorldData().groundMergeStopTiles.find(levelInfo[row * cols + c]) == std::string::npos)
            ++c;
        const int len = c - startC;
        if (len <= 0) return 1;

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
        // go->AddComponent<diji::ShapeRender>();

        const auto object = diji::SceneManager::GetInstance().SpawnGameObject("WorldCollider", std::move(go), center);
        attachToWorldObject(object);
        return len;
    };
    
    for (int row = 0; row < rows; ++row)
    {
        int col = 0;
        while (col < cols)
        {
            const int idx = row * cols + col;
            const char tile = levelInfo[idx];

            if (specialTiles.find(tile) == std::string::npos)
            {
                col += m_Handlers['#'](world, row, col, tile);
                continue;
            }

            auto it = m_Handlers.find(tile);
            if (it != m_Handlers.end())
                col += it->second(world, row, col + colOffset, tile);
            else
                ++col;
        }
    }
    
    m_LastGameObjectsCreated.clear();
    return world;
}

std::vector<const diji::GameObject*> superMarioBros::WorldBuilder::CreateTileObject(const diji::GameObject* world, const int row, const int col, const char tile)
{
    m_LastGameObjectsCreated.clear();

    const auto it = m_Handlers.find(tile);
    if (it == m_Handlers.end())
        return {};  // throw error?

    (void)it->second(world, row, col, tile);
    return m_LastGameObjectsCreated;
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

void superMarioBros::WorldBuilder::AddEnemyCollider(diji::GameObject* enemy, const sf::Vector2f& originalHitboxSize, const float spriteHeight, const float heightScale)
{
    const sf::Vector2f hitboxSize = originalHitboxSize * GetWorldData().nesPixelSize;
    const float bottom = spriteHeight * 0.5f;
    const float height = std::min(bottom + hitboxSize.y * 0.5f, GameData::GetInstance().GetEnemyData().maxHitboxHeight) * heightScale;

    enemy->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ hitboxSize.x, height });
    enemy->GetComponent<diji::Collider>()->SetColliderOffset(sf::Vector2f{ 0.0f, bottom - height * 0.5f });
    // enemy->AddComponent<diji::ShapeRender>(true);
}

void superMarioBros::WorldBuilder::SpawnForegroundTile(const diji::GameObject* world, const int row, const int col, const sf::Vector2i& atlasPos)
{
    const float left = static_cast<float>(col) * GetWorldData().tileSize;
    const float bottom = static_cast<float>(row) * GetWorldData().tileSize;
    const sf::Vector2f center = { left + 25.0f, bottom + 25.0f };

    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::SpriteRenderComponent>("graphics/tiles_sheet.png", sf::Vector2i{50,50}, 1, 0.05f);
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

void superMarioBros::WorldBuilder::SpawnBonusAreaTrigger(const diji::GameObject* world, const sf::Vector2f& center, const sf::Vector2f& size, const diji::Directions entranceDirection)
{
    auto go = std::make_unique<diji::GameObject>();
    go->SetObjectPosition(center);
    go->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, size);
    go->AddComponent<BonusArea>(entranceDirection);

    const auto collider = go->GetComponent<diji::Collider>();
    collider->SetIsMoveable(false);
    collider->SetStatic(true);
    collider->SetTag("bonusArea");
    collider->SetAffectedByGravity(false);
    collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);

    const auto object = diji::SceneManager::GetInstance().SpawnGameObject("E_bonusAreaPipe", std::move(go), center);
    AttachToWorldObject(world, object);
}
