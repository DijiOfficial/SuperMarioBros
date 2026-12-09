#include "ExitMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/Engine.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Core/GameState.h"

void superMarioBros::ExitMenu::Init()
{
    m_TextTemplateUPtr = std::make_unique<diji::GameObject>();
    m_TextTemplateUPtr->AddComponent<diji::TextComp>(m_EditorData.exitConfirmText, "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_TextTemplateUPtr->AddComponent<diji::Render>();

    m_ConfirmText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ExitConfirmText", m_TextTemplateUPtr.get(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.3f });
    m_ConfirmText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_ExitConfirmPanel")->AddTarget(m_ConfirmText);
}

bool superMarioBros::ExitMenu::ActivateMenu()
{
    diji::TimerManager::GetInstance().ClearTimer(m_ConfirmTimerHandle);

    if (m_IsWaitingForConfirm)
    {
        m_IsWaitingForConfirm = false;
        m_ConfirmText->SetActive(false);
        diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::StartMenu));
        return false;
    }

    m_IsWaitingForConfirm = true;
    m_ConfirmText->SetActive(true);
    m_ConfirmTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_IsWaitingForConfirm = false;
        m_ConfirmText->SetActive(false);
    }, m_EditorData.errorMessageDuration);
    return false;
}
