#include "OnScreenKey.h"

#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"

void onScreenKeyboard::OnScreenKey::Init()
{
    m_TextCompPtr = GetOwner()->GetComponent<diji::TextComp>();
}

void onScreenKeyboard::OnScreenKey::SetKey(const char key, const std::string& label, const unsigned int textSize)
{
    m_Key = key;
    m_TextCompPtr->GetText().setString(label);
    m_TextCompPtr->GetText().setCharacterSize(textSize);
}
