#include "HardModeMenu.h"

#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "../../../Singletons/LevelEditorManager.h"

void superMarioBros::HardModeMenu::Init()
{
    m_TextureCompPtr = GetOwner()->GetComponent<diji::TextureComp>();

    LevelEditorManager::GetInstance().OnLevelLoadedEvent.AddListener(this, &HardModeMenu::RefreshIcon);
    LevelEditorManager::GetInstance().OnMapInfoChangedEvent.AddListener(this, &HardModeMenu::RefreshIcon);
    RefreshIcon();
}

bool superMarioBros::HardModeMenu::ActivateMenu()
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    levelEditorManager.SetHardMode(levelEditorManager.GetCurrentMapInfo().hardMode == false);
    return false;
}

void superMarioBros::HardModeMenu::RefreshIcon()
{
    const bool isHardMode = LevelEditorManager::GetInstance().GetCurrentMapInfo().hardMode;
    m_TextureCompPtr->SetTexture(isHardMode ? m_EditorData.hardModeOnIcon : m_EditorData.hardModeOffIcon);
}
