#include "PlayMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/Engine.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Singletons/LevelEditorManager.h"

void superMarioBros::PlayMenu::Init()
{
    m_TextTemplateUPtr = std::make_unique<diji::GameObject>();
    m_TextTemplateUPtr->AddComponent<diji::TextComp>("PLAY", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_TextTemplateUPtr->AddComponent<diji::Render>();

    m_ErrorText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_PlayErrorText", m_TextTemplateUPtr.get(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.3f });
    m_ErrorText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_PlayErrorPanel")->AddTarget(m_ErrorText);
}

bool superMarioBros::PlayMenu::ActivateMenu()
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const std::string missingRequirement = levelEditorManager.GetMissingPlayRequirement();
    if (missingRequirement.empty() == false)
    {
        ShowError(missingRequirement);
        return false;
    }

    levelEditorManager.StartPlayTest();
    return false;
}

void superMarioBros::PlayMenu::ShowError(const std::string& message)
{
    m_ErrorText->GetComponent<diji::TextComp>()->GetText().setString(message);
    m_ErrorText->SetActive(true);

    diji::TimerManager::GetInstance().ClearTimer(m_ErrorTimerHandle);
    m_ErrorTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_ErrorText->SetActive(false);
    }, m_EditorData.errorMessageDuration);
}
