#include "PowerUpBlock.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "../../PowerUps/MushroomScript.h"
#include "../../../Singletons/GameData.h"
#include "../../../Singletons/GameManager.h"

void superMarioBros::PowerUpBlock::Init()
{
    BaseBlock::Init();
    
    m_AudioName = "smb_powerup_appears.wav";
}

std::unique_ptr<diji::GameObject> superMarioBros::PowerUpBlock::CreatePowerUpTemplate()
{
    auto itemTemplate = std::make_unique<diji::GameObject>();
    itemTemplate->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, GameData::GetInstance().GetPowerUpData().hitbox * GameData::GetInstance().GetWorldData().nesPixelSize);
    itemTemplate->GetComponent<diji::Collider>()->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    itemTemplate->GetComponent<diji::Collider>()->SetAffectedByGravity(false);
    itemTemplate->GetComponent<diji::Collider>()->SetTag("powerUp");
    return itemTemplate;
}

void superMarioBros::PowerUpBlock::AddPowerUpVisual(diji::GameObject* itemTemplate)
{
    if (GameManager::GetInstance().GetCurrentPlayerState() == PlayerHealthState::Small)
    {
        itemTemplate->AddComponent<diji::TextureComp>("graphics/mushroom.png");
        itemTemplate->AddComponent<diji::Render>();
        itemTemplate->AddComponent<MushroomScript>(IPowerUp::PowerUpType::Mushroom, true);
    }
    else
    {
        itemTemplate->AddComponent<diji::SpriteRenderComponent>("graphics/fireFlower.png", sf::Vector2i{ 50, 50 }, 4, 0.065f);
        itemTemplate->AddComponent<BasePowerUp>(IPowerUp::PowerUpType::FireFlower, false);
    }
}

void superMarioBros::PowerUpBlock::CreateItemTemplate()
{
    m_ItemTemplateUPtr = CreatePowerUpTemplate();
}

void superMarioBros::PowerUpBlock::OnAnimationEnd()
{
    AddPowerUpVisual(m_ItemTemplateUPtr.get());
}
