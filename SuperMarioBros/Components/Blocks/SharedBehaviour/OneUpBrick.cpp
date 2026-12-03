#include "OneUpBrick.h"

#include "Engine/Core/GameObject.h"
#include "../HiddenBlock/HiddenBlock.h"

void superMarioBros::OneUpBrick::Init()
{
    BaseBlock::Init();

    m_AudioName = "smb_powerup_appears.wav";
}

void superMarioBros::OneUpBrick::CreateItemTemplate()
{
    m_ItemTemplateUPtr = HiddenBlock::CreateOneUpMushroomTemplate();
}
