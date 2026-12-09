#include "PauseMenu.h"

#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/PauseSingleton.h"
#include "MainMenuSelection.h"
#include "../../../Singletons/GameManager.h"

#include <stdexcept>

superMarioBros::PauseMenu::PauseMenu(diji::GameObject* ownerPtr, std::vector<diji::GameObject*> optionTexts, diji::GameObject* cursor)
    : Component{ ownerPtr }
    , m_OptionTexts{ std::move(optionTexts) }
    , m_Cursor{ cursor }
{
    if (m_OptionTexts.size() != static_cast<size_t>(Option::ReturnToMenu) + 1)
        throw std::runtime_error("Pause menu needs exactly one text per menu option.");
}

void superMarioBros::PauseMenu::Start()
{
    SetMenuVisible(false);
}

void superMarioBros::PauseMenu::Open()
{
    diji::PauseSingleton& pause = diji::PauseSingleton::GetInstance();
    if (pause.GetIsPaused())
        return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_pause.wav", false);
    pause.SetIsPaused(true);
    m_IsConfirmButtonPressedWhilePaused = false;
    m_SelectedIndex = static_cast<int>(Option::Continue);
    SetMenuVisible(true);
    MainMenuSelection::PlaceCursor(m_Cursor, m_OptionTexts[m_SelectedIndex]);
}

void superMarioBros::PauseMenu::Continue() const
{
    diji::PauseSingleton& pause = diji::PauseSingleton::GetInstance();
    if (pause.GetIsPaused() == false)
        return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_pause.wav", false);
    pause.SetIsPaused(false);
    SetMenuVisible(false);
}

void superMarioBros::PauseMenu::ConfirmSelection()
{
    if (diji::PauseSingleton::GetInstance().GetIsPaused() == false)
        return;

    switch (static_cast<Option>(m_SelectedIndex))
    {
    case Option::Continue:
        Continue();
        break;
    case Option::ReturnToMenu:
        SetMenuVisible(false);
        GameManager::GetInstance().ReturnToMainMenu();
        break;
    }
}

void superMarioBros::PauseMenu::MoveSelection(const int direction)
{
    if (diji::PauseSingleton::GetInstance().GetIsPaused() == false)
        return;

    const int optionCount = static_cast<int>(m_OptionTexts.size());
    m_SelectedIndex = ((m_SelectedIndex + direction) % optionCount + optionCount) % optionCount;
    MainMenuSelection::PlaceCursor(m_Cursor, m_OptionTexts[m_SelectedIndex]);
}

void superMarioBros::PauseMenu::PressConfirmButton()
{
    m_IsConfirmButtonPressedWhilePaused = diji::PauseSingleton::GetInstance().GetIsPaused();
}

void superMarioBros::PauseMenu::ReleaseConfirmButton()
{
    if (m_IsConfirmButtonPressedWhilePaused == false)
        return;

    m_IsConfirmButtonPressedWhilePaused = false;
    ConfirmSelection();
}

void superMarioBros::PauseMenu::SetMenuVisible(const bool isVisible) const
{
    for (diji::GameObject* optionText : m_OptionTexts)
        optionText->SetActive(isVisible);

    m_Cursor->SetActive(isVisible);
}
