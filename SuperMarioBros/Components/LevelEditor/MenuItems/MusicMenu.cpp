#include "MusicMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <iterator>

void superMarioBros::MusicMenu::Init()
{
    m_TextTemplateUPtr = std::make_unique<diji::GameObject>();
    m_TextTemplateUPtr->AddComponent<diji::TextComp>("music name", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_TextTemplateUPtr->AddComponent<diji::Render>();

    m_Panel = MarioHelpers::SpawnCanvasPanel("ZZ_MusicMenuPanel");
}

bool superMarioBros::MusicMenu::ActivateMenu()
{
    ClearEntries();

    const GameData& gameData = GameData::GetInstance();
    const std::string& currentMusic = LevelEditorManager::GetInstance().GetCurrentMapInfo().music;

    m_Entries.push_back(MusicEntry{ .name = gameData.GetAutomaticMusicName(), .file = {} });
    for (const auto& [name, file] : gameData.GetMusicTracks())
        m_Entries.push_back(MusicEntry{ .name = name, .file = file });

    if (std::ranges::find(m_Entries, currentMusic, &MusicEntry::file) == m_Entries.end())
        m_Entries.push_back(MusicEntry{ .name = currentMusic, .file = currentMusic });

    const sf::Vector2f menuPosition = GetOwner()->GetRootComponent()->GetWorldPosition();
    const float xPos = menuPosition.x + static_cast<float>(m_EditorData.loadMenuInitialSpacing);
    float yPos = menuPosition.y + static_cast<float>(m_EditorData.loadMenuInitialSpacing);

    for (MusicEntry& entry : m_Entries)
    {
        yPos += static_cast<float>(m_EditorData.loadMenuItemSpacing);
        entry.textObject = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_MusicName", m_TextTemplateUPtr.get(), sf::Vector2f{ xPos, yPos });
        m_Panel->AddTarget(entry.textObject);

        sf::Text& text = entry.textObject->GetComponent<diji::TextComp>()->GetText();
        text.setString(entry.name);
        const sf::FloatRect bounds = text.getGlobalBounds();
        entry.arrowPosition = sf::Vector2f{ entry.textObject->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - static_cast<float>(m_EditorData.menuSelectorSpacing), yPos };
    }

    const auto currentEntry = std::ranges::find(m_Entries, currentMusic, &MusicEntry::file);
    m_SelectedIndex = static_cast<int>(std::distance(m_Entries.begin(), currentEntry));
    m_Panel->AddTarget(m_MenuArrow);
    m_MenuArrow->SetObjectPosition(m_Entries[m_SelectedIndex].arrowPosition);
    m_MenuArrow->SetActive(true);
    return true;
}

void superMarioBros::MusicMenu::CloseMenu()
{
    ClearEntries();
    m_MenuArrow->SetActive(false);
}

void superMarioBros::MusicMenu::Move(const sf::Vector2f& direction, const bool isStart)
{
    if (diji::Helpers::AreFloatEqual(direction.y, 0.0f) || isStart == false || m_Entries.empty())
        return;

    const int count = static_cast<int>(m_Entries.size());
    const int delta = direction.y > 0.0f ? 1 : -1;
    m_SelectedIndex = (m_SelectedIndex + delta + count) % count;

    m_MenuArrow->SetObjectPosition(m_Entries[m_SelectedIndex].arrowPosition);
}

bool superMarioBros::MusicMenu::Select()
{
    LevelEditorManager::GetInstance().SetMusic(m_Entries[m_SelectedIndex].file);
    return false;
}

void superMarioBros::MusicMenu::ClearEntries()
{
    for (const MusicEntry& entry : m_Entries)
        entry.textObject->Destroy();

    m_Entries.clear();
    m_Panel->ClearTargets();
}
