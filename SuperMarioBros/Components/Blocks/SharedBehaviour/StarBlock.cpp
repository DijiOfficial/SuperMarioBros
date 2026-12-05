#include "StarBlock.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Core/GameObject.h"
#include "../../PowerUps/StarPower.h"
#include "../../../Singletons/GameData.h"

void superMarioBros::StarBlock::Init()
{
    BaseBlock::Init();

    m_AudioName = "smb_powerup_appears.wav";
}

std::unique_ptr<diji::GameObject> superMarioBros::StarBlock::CreateStarTemplate()
{
    auto itemTemplate = std::make_unique<diji::GameObject>();
    itemTemplate->AddComponent<diji::SpriteRenderComponent>("graphics/star.png", sf::Vector2i{ 50,50 }, 4, 0.035f);
    itemTemplate->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, GameData::GetInstance().GetPowerUpData().hitbox * GameData::GetInstance().GetWorldData().nesPixelSize);
    itemTemplate->AddComponent<StarPower>(IPowerUp::PowerUpType::Star, false);
    return itemTemplate;
}

void superMarioBros::StarBlock::CreateItemTemplate()
{
    m_ItemTemplateUPtr = CreateStarTemplate();
}