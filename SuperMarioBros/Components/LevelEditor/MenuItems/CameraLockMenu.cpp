#include "CameraLockMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/Engine.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Singletons/LevelEditorManager.h"

void superMarioBros::CameraLockMenu::Init()
{
    m_TextureCompPtr = GetOwner()->GetComponent<diji::TextureComp>();

    m_TextTemplateUPtr = std::make_unique<diji::GameObject>();
    m_TextTemplateUPtr->AddComponent<diji::TextComp>("CAMERA", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_TextTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_TextTemplateUPtr->AddComponent<diji::Render>();

    m_ErrorText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_CameraLockErrorText", m_TextTemplateUPtr.get(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.3f });
    m_ErrorText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_CameraLockErrorPanel")->AddTarget(m_ErrorText);

    LevelEditorManager::GetInstance().OnLevelLoadedEvent.AddListener(this, &CameraLockMenu::RefreshIcon);
    LevelEditorManager::GetInstance().OnMapInfoChangedEvent.AddListener(this, &CameraLockMenu::RefreshIcon);
    RefreshIcon();
}

bool superMarioBros::CameraLockMenu::ActivateMenu()
{
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const MapInfo& mapInfo = levelEditorManager.GetCurrentMapInfo();
    if (mapInfo.type == MapType::Level)
    {
        ShowError("Camera lock only works in bonus and exit areas");
        return false;
    }

    levelEditorManager.SetCameraLocked(mapInfo.lockCamera == false);
    return false;
}

void superMarioBros::CameraLockMenu::RefreshIcon() const
{
    const bool isLocked = LevelEditorManager::GetInstance().GetCurrentMapInfo().lockCamera;
    m_TextureCompPtr->SetTexture(isLocked ? m_EditorData.cameraLockedIcon : m_EditorData.cameraUnlockedIcon);
}

void superMarioBros::CameraLockMenu::ShowError(const std::string& message)
{
    m_ErrorText->GetComponent<diji::TextComp>()->GetText().setString(message);
    m_ErrorText->SetActive(true);

    diji::TimerManager::GetInstance().ClearTimer(m_ErrorTimerHandle);
    m_ErrorTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_ErrorText->SetActive(false);
    }, m_EditorData.errorMessageDuration);
}
