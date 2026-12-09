#include "MainMenuSelection.h"

#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Core/GameState.h"
#include "../../../Singletons/GameData.h"

#include <array>
#include <stdexcept>

namespace
{
    constexpr std::array OPTION_SCENES{ superMarioBros::superMarioBrosState::LivesDisplayMenu, superMarioBros::superMarioBrosState::LevelEditor };
}

superMarioBros::MainMenuSelection::MainMenuSelection(diji::GameObject* ownerPtr, std::vector<diji::GameObject*> optionTexts)
    : Component{ ownerPtr }
    , m_OptionTexts{ std::move(optionTexts) }
{
    if (m_OptionTexts.size() != OPTION_SCENES.size())
        throw std::runtime_error("Main menu needs exactly one text per menu option.");
}

void superMarioBros::MainMenuSelection::Start()
{
    RefreshCursor();
}

void superMarioBros::MainMenuSelection::MoveSelection(const int direction)
{
    const int optionCount = static_cast<int>(m_OptionTexts.size());
    m_SelectedIndex = ((m_SelectedIndex + direction) % optionCount + optionCount) % optionCount;
    RefreshCursor();
}

void superMarioBros::MainMenuSelection::ConfirmSelection() const
{
    diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(OPTION_SCENES[m_SelectedIndex]));
}

void superMarioBros::MainMenuSelection::PlaceCursor(const diji::GameObject* cursor, const diji::GameObject* optionText)
{
    const float textWidth = optionText->GetComponent<diji::TextComp>()->GetText().getLocalBounds().size.x;
    const sf::Vector2f optionPosition = optionText->GetObjectPosition();
    cursor->SetObjectPosition(sf::Vector2f{ optionPosition.x - textWidth * 0.5f - GameData::GetInstance().GetHudData().mainMenuCursorGap, optionPosition.y });
}

void superMarioBros::MainMenuSelection::RefreshCursor() const
{
    PlaceCursor(GetOwner(), m_OptionTexts[m_SelectedIndex]);
}
