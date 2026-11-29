#include "OneUpBrick.h"
#include "../HiddenBlock/OneUpBlock.h"
#include "Engine/Core/GameObject.h"

void superMarioBros::OneUpBrick::Init()
{
    BaseBlock::Init();

    m_AudioName = "smb_powerup_appears.wav";
}

void superMarioBros::OneUpBrick::CreateItemTemplate()
{
    m_ItemTemplateUPtr = OneUpBlock::CreateOneUpMushroomTemplate();
}
