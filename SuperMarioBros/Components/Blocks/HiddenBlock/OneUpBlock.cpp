#include "OneUpBlock.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "../../PowerUps/MushroomScript.h"

void superMarioBros::OneUpBlock::Init()
{
    BaseBlock::Init();

    m_AudioName = "smb_powerup_appears.wav";
}

std::unique_ptr<diji::GameObject> superMarioBros::OneUpBlock::CreateOneUpMushroomTemplate()
{
    auto itemTemplate = std::make_unique<diji::GameObject>();
    itemTemplate->AddComponent<diji::TextureComp>("graphics/oneUpMushroom.png");
    itemTemplate->AddComponent<diji::Render>();
    itemTemplate->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ 50, 50 });
    itemTemplate->AddComponent<MushroomScript>(IPowerUp::PowerUpType::OneUpMushroom, true, std::string{ "1UP" });
    return itemTemplate;
}

void superMarioBros::OneUpBlock::CreateItemTemplate()
{
    m_ItemTemplateUPtr = CreateOneUpMushroomTemplate();
}
