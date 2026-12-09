#include "CoverModeMenu.h"

#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "../../../Singletons/LevelEditorManager.h"

void superMarioBros::CoverModeMenu::Init()
{
    m_TextureCompPtr = GetOwner()->GetComponent<diji::TextureComp>();

    LevelEditorManager::GetInstance().OnCoverModeChangedEvent.AddListener(this, &CoverModeMenu::RefreshIcon);
    RefreshIcon();
}

bool superMarioBros::CoverModeMenu::ActivateMenu()
{
    LevelEditorManager::GetInstance().ToggleCoverMode();
    return false;
}

void superMarioBros::CoverModeMenu::RefreshIcon() const
{
    const bool isBackgroundOnly = LevelEditorManager::GetInstance().GetCoverMode() == CoverMode::BackgroundOnly;
    m_TextureCompPtr->SetTexture(isBackgroundOnly ? m_EditorData.coverBackgroundIcon : m_EditorData.coverEverythingIcon);
}
