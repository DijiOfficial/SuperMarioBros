#include "MarioHelpers.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Panel.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "../Components/Other/Coins/SmallCoinScript.h"
#include "../Interfaces/IBumpable.h"
#include "../Singletons/GameData.h"
#include "../Singletons/GameManager.h"

const std::vector<int> superMarioBros::MarioHelpers::s_StompPointsTable =
{
    100,   // 1st stomp
    200,   // 2nd stomp  
    400,   // 3rd stomp
    500,   // 4th stomp
    800,   // 5th stomp
    1000,  // 6th stomp
    2000,  // 7th stomp
    4000,  // 8th stomp
    5000,  // 9th stomp
    8000   // 10th stomp
    // 11th+ stomps give 1-Up (handled separately)
};

bool superMarioBros::MarioHelpers::DoesPlayerHitBottomOfBlock(const sf::Vector2f& playerCenter, const sf::FloatRect& blockAABB, const sf::Vector2f& normal)
{
    const sf::Vector2f blockCenter{ blockAABB.position.x + blockAABB.size.x * 0.5f, blockAABB.position.y  + blockAABB.size.y * 0.5f };
    const sf::Vector2f halfExtents{ blockAABB.size.x * 0.5f, blockAABB.size.y * 0.5f };

    const sf::Vector2f normalizedNormal = diji::Helpers::Normalize(normal);
    const sf::Vector2f tangent{ -normalizedNormal.y, normalizedNormal.x };

    const sf::Vector2f rel = playerCenter - blockCenter;
    const float coordAlongTangent = rel.x * tangent.x + rel.y * tangent.y;
    const float halfExtentAlongTangent = std::abs(tangent.x) * halfExtents.x + std::abs(tangent.y) * halfExtents.y + 8.0f;

    // is block above player center
    const bool noHit = std::abs(coordAlongTangent) > halfExtentAlongTangent;
    if (noHit == false)
        diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_bump.wav", false);
    
    return noHit;
}

void superMarioBros::MarioHelpers::CheckForCollisionAboveBlock(const diji::Collider* collider)
{
    const sf::Vector2f origin = collider->GetPosition();
    const float offset = GameData::GetInstance().GetBlockData().bumpAreaHalfWidth;
    const float height = GameData::GetInstance().GetBlockData().bumpAreaHeight;
    const sf::FloatRect area{ sf::Vector2f{ origin.x - offset, origin.y - offset - height }, sf::Vector2f{ offset * 2.0f, height } };

    std::vector<const diji::Collider*> hits;
    diji::SceneManager::GetInstance().GetPhysicsWorld()->OverlapAABB(area, hits, collider);

    for (const diji::Collider* hit : hits)
    {
        const std::string& tag = hit->GetTag();
        if (tag != "enemy" && tag != "koopa" && tag != "spiny" && tag != "powerUp" && tag != "coin") continue;

        diji::InterfaceRegistry::GetInterface<superMarioBros::IBumpable>(hit->GetParent())->HandleBumpedBehavior(true);
    }
}

std::string superMarioBros::MarioHelpers::GetStompPointsAsString(const int bounceMultiplier)
{
    // Clamp to valid range (1-based index)
    const int index = bounceMultiplier - 1;
    
    if (index < 0 || index >= static_cast<int>(s_StompPointsTable.size()))
    {
        GameManager::GetInstance().AddLife();
        return "1UP";
    }

    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(s_StompPointsTable[index]);
    return std::to_string(s_StompPointsTable[index]);
}

void superMarioBros::MarioHelpers::SpawnCoinAboveBlock(const sf::Vector2f& colliderCenterPos)
{
    auto coinTest = std::make_unique<diji::GameObject>();
    coinTest->SetObjectPosition(sf::Vector2f{ 600,0 });
    coinTest->AddComponent<diji::SpriteRenderComponent>("graphics/smallCoins.png", sf::Vector2i{ 25,50 }, 4, 0.03f);
    coinTest->AddComponent<SmallCoinScript>();
    coinTest->SetRenderLayer(GameData::GetInstance().GetWorldData().coinRenderLayer);
    diji::SceneManager::GetInstance().SpawnGameObject("G_SmallCoin", std::move(coinTest), { colliderCenterPos.x, colliderCenterPos.y - 50.0f });
}

diji::Panel* superMarioBros::MarioHelpers::SpawnCanvasPanel(const std::string& name)
{
    auto panelObject = std::make_unique<diji::GameObject>();
    panelObject->AddComponent<diji::Panel>(GameData::GetInstance().GetPanelStyle());
    panelObject->SetRenderLayer(GameData::GetInstance().GetHudData().panelCanvasRenderLayer);

    return diji::SceneManager::GetInstance().AddGameObjectToCanvas(name, std::move(panelObject), sf::Vector2f{ 0.0f, 0.0f })->GetComponent<diji::Panel>();
}

diji::Panel* superMarioBros::MarioHelpers::SpawnWorldPanel(const std::string& name, const sf::Vector2f& position, const int renderLayer)
{
    auto panelObject = std::make_unique<diji::GameObject>();
    panelObject->AddComponent<diji::Panel>(GameData::GetInstance().GetPanelStyle());
    panelObject->SetRenderLayer(renderLayer);

    return diji::SceneManager::GetInstance().SpawnGameObject(name, std::move(panelObject), position)->GetComponent<diji::Panel>();
}
