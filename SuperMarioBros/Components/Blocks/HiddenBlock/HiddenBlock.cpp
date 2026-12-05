#include "HiddenBlock.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "../SharedBehaviour/PowerUpBlock.h"
#include "../SharedBehaviour/StarBlock.h"
#include "../../PowerUps/MushroomScript.h"
#include "../../../Singletons/GameData.h"

#include <string>

void superMarioBros::HiddenBlock::Init()
{
    BaseBlock::Init();

    if (m_ItemSpawnType != ItemSpawnType::None && m_ItemSpawnType != ItemSpawnType::Coin)
        m_AudioName = "smb_powerup_appears.wav";
}

void superMarioBros::HiddenBlock::Start()
{
    const auto spriteRender = GetOwner()->GetComponent<diji::SpriteRenderComponent>();
    spriteRender->SetStartingFrame(2, 0);
    spriteRender->SetTotalAnimationFrames(0);
    spriteRender->SetFrameDuration(0);
    spriteRender->SetLooping(false);
    spriteRender->Pause();
    spriteRender->SetCurrentAnimationFrame(0);

    spriteRender->UpdateFrame();
}

std::unique_ptr<diji::GameObject> superMarioBros::HiddenBlock::CreateOneUpMushroomTemplate()
{
    auto itemTemplate = std::make_unique<diji::GameObject>();
    itemTemplate->AddComponent<diji::TextureComp>("graphics/oneUpMushroom.png");
    itemTemplate->AddComponent<diji::Render>();
    itemTemplate->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, GameData::GetInstance().GetPowerUpData().hitbox * GameData::GetInstance().GetWorldData().nesPixelSize);
    itemTemplate->AddComponent<MushroomScript>(IPowerUp::PowerUpType::OneUpMushroom, true, std::string{ "1UP" });
    return itemTemplate;
}

void superMarioBros::HiddenBlock::OnAnimationStart()
{
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Block);
    BaseBlock::OnAnimationStart();
}

void superMarioBros::HiddenBlock::OnAnimationEnd()
{
    if (m_ItemSpawnType == ItemSpawnType::PowerUp)
        PowerUpBlock::AddPowerUpVisual(m_ItemTemplateUPtr.get());
}

void superMarioBros::HiddenBlock::CreateItemTemplate()
{
    switch (m_ItemSpawnType)
    {
    case ItemSpawnType::PowerUp:
        m_ItemTemplateUPtr = PowerUpBlock::CreatePowerUpTemplate();
        break;
    case ItemSpawnType::StarPowerUp:
        m_ItemTemplateUPtr = StarBlock::CreateStarTemplate();
        break;
    case ItemSpawnType::OneUpMushroom:
        m_ItemTemplateUPtr = CreateOneUpMushroomTemplate();
        break;
    case ItemSpawnType::None:
    case ItemSpawnType::Coin:
        break;
    }
}