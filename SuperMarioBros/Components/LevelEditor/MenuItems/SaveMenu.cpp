#include "SaveMenu.h"

#include "Engine/Components/Blinking.h"
#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Input/InputManager.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/JSONLoader.h"
#include "Engine/Singleton/SceneManager.h"
#include "../OnScreenKeyboard/OnScreenKeyboardManager.h"
#include "../../../Helpers/LevelData.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Helpers/WebFileBridge.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <exception>
#include <optional>

void superMarioBros::SaveMenu::Init()
{
    auto keyboard = std::make_unique<diji::GameObject>();
    keyboard->AddComponent<onScreenKeyboard::OnScreenKeyboardManager>();
    m_KeyboardManagerRef = keyboard->GetComponent<onScreenKeyboard::OnScreenKeyboardManager>();
    diji::SceneManager::GetInstance().SpawnGameObject("X_Keyboard", std::move(keyboard), sf::Vector2f{0, 0 });
    
    m_ConfirmMenu = diji::SceneManager::GetInstance().SpawnGameObject("X_KeyboardMenu", std::make_unique<diji::GameObject>(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.5f });

    m_ItemTemplateUPtr = std::make_unique<diji::GameObject>();
    m_ItemTemplateUPtr->AddComponent<diji::TextComp>("SAVE", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_ItemTemplateUPtr->AddComponent<diji::Render>();

    const auto& buttonSave = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonYES", m_ItemTemplateUPtr.get(), sf::Vector2f{ -m_EditorData.saveMenuItemSpacing * 2, 0 });
    const auto& buttonReturn = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonNO", m_ItemTemplateUPtr.get(), sf::Vector2f{ m_EditorData.saveMenuItemSpacing * 2, 0 });
    
    m_FakeCursor = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonNO", m_ItemTemplateUPtr.get(), sf::Vector2f{ m_EditorData.saveMenuItemSpacing * 2, 0 });
    m_LevelText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_Text", m_ItemTemplateUPtr.get(), sf::Vector2f{ 0, -m_EditorData.saveMenuItemSpacing });
    m_LevelText->SetObjectPosition(m_ConfirmMenu->GetObjectPosition() - sf::Vector2f{ 0, window::VIEWPORT.y * 0.05f });
    m_FakeCursor->SetObjectPosition(m_LevelText->GetObjectPosition());
    const auto& blink = m_FakeCursor->AddComponent<diji::Blinking>(0.2f, 0.2f);
    blink->InitializeRenderComp();
    m_FakeCursor->GetComponent<diji::TextComp>()->GetText().setString("|");
    m_FakeCursor->SetActive(false);
    
    buttonReturn->GetComponent<diji::TextComp>()->GetText().setString("RETURN");
#ifdef __EMSCRIPTEN__
    const auto& buttonDownload = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonDownload", m_ItemTemplateUPtr.get(), sf::Vector2f{ 0, 0 });
    buttonDownload->GetComponent<diji::TextComp>()->GetText().setString("DOWNLOAD");
    const auto& buttonUpload = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonUpload", m_ItemTemplateUPtr.get(), sf::Vector2f{ 0, 0 });
    buttonUpload->GetComponent<diji::TextComp>()->GetText().setString("UPLOAD");
    LayOutButtonRow({ buttonSave, buttonDownload, buttonUpload, buttonReturn });
    buttonDownload->AttachToObject(m_ConfirmMenu, false);
    buttonUpload->AttachToObject(m_ConfirmMenu, false);
#endif
    buttonSave->AttachToObject(m_ConfirmMenu, false);
    buttonReturn->AttachToObject(m_ConfirmMenu, false);

    m_LevelNameText = m_LevelText->GetComponent<diji::TextComp>();
    m_ConfirmMenu->SetActive(false);
    m_LevelText->SetActive(false);
    
    m_Buttons = { SaveButton::Save, SaveButton::Return };
    m_ButtonPositions = { GetSelectorPosition(buttonSave), GetSelectorPosition(buttonReturn) };
#ifdef __EMSCRIPTEN__
    m_Buttons.insert(m_Buttons.begin() + 1, { SaveButton::Download, SaveButton::Upload });
    m_ButtonPositions.insert(m_ButtonPositions.begin() + 1, { GetSelectorPosition(buttonDownload), GetSelectorPosition(buttonUpload) });
#endif

    //yes no confirmation menu
    m_YesNoMenu = diji::SceneManager::GetInstance().SpawnGameObject("X_YesNoMenu", std::make_unique<diji::GameObject>(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.5f });
    const auto& yes = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonYES_YES", m_ItemTemplateUPtr.get(), sf::Vector2f{ -m_EditorData.saveMenuItemSpacing * 2, 0 });
    const auto& no = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ButtonNO_NO", m_ItemTemplateUPtr.get(), sf::Vector2f{ m_EditorData.saveMenuItemSpacing * 2, 0 });
    const auto& confirmText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_ConfirmText", m_ItemTemplateUPtr.get(), sf::Vector2f{ 0, m_EditorData.saveMenuItemSpacing * -2 });

    yes->AttachToObject(m_YesNoMenu, false);
    no->AttachToObject(m_YesNoMenu, false);
    confirmText->AttachToObject(m_YesNoMenu, false);
    yes->GetComponent<diji::TextComp>()->GetText().setString("YES");
    no->GetComponent<diji::TextComp>()->GetText().setString("NO");
    confirmText->GetComponent<diji::TextComp>()->GetText().setString("This level already exists. Overwrite?");
    m_YesPosition = GetSelectorPosition(yes);
    m_NoPosition = GetSelectorPosition(no);
    m_YesNoMenu->SetActive(false);

    diji::Panel* namePanel = MarioHelpers::SpawnCanvasPanel("ZZ_SaveNamePanel");
    namePanel->AddTarget(m_LevelText);
    namePanel->AddTarget(m_ConfirmMenu);
    namePanel->AddTarget(m_KeyboardManagerRef->GetKeyboardObject());
    MarioHelpers::SpawnCanvasPanel("ZZ_SaveOverwritePanel")->AddTarget(m_YesNoMenu);

    m_SaveErrorText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_SaveErrorText", m_ItemTemplateUPtr.get(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.3f });
    m_SaveErrorText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_SaveErrorPanel")->AddTarget(m_SaveErrorText);
}

void superMarioBros::SaveMenu::Update()
{
#ifdef __EMSCRIPTEN__
    const std::optional<WebResult> uploadResult = WebFileBridge::TakeResult(WebRequest::Upload);
    if (uploadResult.has_value() == false)
        return;

    if (uploadResult->isSuccess == false)
    {
        ShowSaveError(uploadResult->text);
        return;
    }

    const JSONLoader::json resultData = JSONLoader::json::parse(uploadResult->text, nullptr, false);
    if (resultData.is_object() && resultData.contains("code") && resultData.at("code").is_string())
    {
        const std::string code = resultData.at("code").get<std::string>();
        if (resultData.contains("deleteKey") && resultData.at("deleteKey").is_string())
            LevelData::SaveUploadKey(code, resultData.at("deleteKey").get<std::string>());

        ShowSaveError("Uploaded! Level code: " + code);
    }
    else
        ShowSaveError("Uploaded!");
#endif
}

bool superMarioBros::SaveMenu::ActivateMenu()
{
    const bool isNewLevel = LevelEditorManager::GetInstance().GetCurrentLevelName() == "New Level";
    const std::string& levelName = isNewLevel ? "Custom Level" : LevelEditorManager::GetInstance().GetCurrentLevelName();

    m_LevelNameText->GetText().setString(levelName);
    m_IsFirstTimeEditing = isNewLevel;
    m_ConfirmMenu->SetActive(true);
    m_MenuArrow->SetActive(true);
    m_LevelText->SetActive(true);

    m_LevelNamePosition = GetSelectorPosition(m_LevelNameText);
    m_MenuArrow->SetObjectPosition(m_LevelNamePosition);
    m_IsEditingLevelName = true;
    m_IsTyping = false;
    
    return true;
}

void superMarioBros::SaveMenu::CloseMenu()
{
    if (m_IsConfirmChoice)
    {
        m_IsConfirmChoice = false;
        m_YesNoMenu->SetActive(false);
        m_ConfirmMenu->SetActive(true);
        m_MenuArrow->SetObjectPosition(m_ButtonPositions[m_SelectedButtonIndex]);
        return;
    }
    
    if (m_IsTyping)
    {
        diji::InputManager::GetInstance().StopTextInput();
        m_KeyboardManagerRef->Toggle();
        m_IsTyping = false;
        m_ConfirmMenu->SetActive(true);
        m_MenuArrow->SetActive(true);
        m_LevelText->AddObjectWorldOffset(sf::Vector2f{ 0, 75 });
        if (m_LevelNameText->GetText().getString().isEmpty())
        {
            m_IsFirstTimeEditing = true;
            m_LevelNameText->GetText().setString("Custom Level");
        }
        m_FakeCursor->SetActive(false);
        
        m_LevelNamePosition = GetSelectorPosition(m_LevelNameText);
        m_MenuArrow->SetObjectPosition(m_LevelNamePosition);
        m_IsEditingLevelName = true;
        return;
    }

    m_LevelText->SetActive(false);
    m_ConfirmMenu->SetActive(false);
    m_MenuArrow->SetActive(false);
    m_IsEditingLevelName = false;
}

void superMarioBros::SaveMenu::Move(const sf::Vector2f& direction, const bool isStart)
{
    if (isStart == false)
        return;

    if (m_IsTyping)
    {
        m_KeyboardManagerRef->Move(direction);
        return;
    }

    if (m_IsConfirmChoice)
    {
        if (diji::Helpers::AreFloatEqual(direction.x, 0.0f))
            return;
        
        m_IsYesSelected = m_IsYesSelected == false;
        m_MenuArrow->SetObjectPosition(m_IsYesSelected ? m_YesPosition : m_NoPosition);
        
        return;
    }
    
    if (diji::Helpers::AreFloatEqual(direction.y, 0.0f) == false)
    {
        if (m_IsEditingLevelName)
        {
            m_SelectedButtonIndex = 0;
            m_MenuArrow->SetObjectPosition(m_ButtonPositions[m_SelectedButtonIndex]);
            m_IsEditingLevelName = false;
        }
        else
        {
            m_LevelNamePosition = GetSelectorPosition(m_LevelNameText);
            m_MenuArrow->SetObjectPosition(m_LevelNamePosition);
            m_IsEditingLevelName = true;
        }
        return;
    }
    
    if (m_IsEditingLevelName)
        return;
    
    const int buttonCount = static_cast<int>(m_Buttons.size());
    m_SelectedButtonIndex = (m_SelectedButtonIndex + (direction.x > 0.0f ? 1 : -1) + buttonCount) % buttonCount;
    m_MenuArrow->SetObjectPosition(m_ButtonPositions[m_SelectedButtonIndex]);
}

bool superMarioBros::SaveMenu::Select()
{   
    if (m_IsConfirmChoice)
    {
        m_YesNoMenu->SetActive(false);
        m_IsConfirmChoice = false;

        if (m_IsYesSelected)
        {
            SaveLevel();
            return false;
        }
        
        m_ConfirmMenu->SetActive(true);
        m_MenuArrow->SetObjectPosition(m_ButtonPositions[m_SelectedButtonIndex]);
        return true;
    }
    
    if (m_IsTyping)
    {
        HandleTypedCharacter(static_cast<unsigned char>(m_KeyboardManagerRef->ConfirmSelection()));
        return true;
    }

    if (m_IsEditingLevelName)
    {
        if (m_IsFirstTimeEditing)
        {
            m_LevelNameText->GetText().setString("");
            m_IsFirstTimeEditing = false;
        }
        
        m_FakeCursor->SetActive(true);
        m_LevelText->AddObjectWorldOffset(sf::Vector2f{ 0, -75 });
        UpdateCursorPosition();
        m_ConfirmMenu->SetActive(false);
        m_MenuArrow->SetActive(false);
        m_KeyboardManagerRef->Toggle();
        m_IsTyping = true;
        StartTyping();
        return true;
    }

    if (m_Buttons[m_SelectedButtonIndex] == SaveButton::Download)
    {
        DownloadLevel();
        return false;
    }

    if (m_Buttons[m_SelectedButtonIndex] == SaveButton::Upload)
    {
        UploadLevel();
        return false;
    }

    if (m_Buttons[m_SelectedButtonIndex] == SaveButton::Save)
    {
        if (LevelEditorManager::GetInstance().DoesLevelExist(m_LevelNameText->GetText().getString()))
        {
            m_YesNoMenu->SetActive(true);
            m_ConfirmMenu->SetActive(false);
            m_MenuArrow->SetObjectPosition(m_IsYesSelected ? m_YesPosition : m_NoPosition);
            m_IsConfirmChoice = true;
            return true;
        }
        
        SaveLevel();
    }

    return false;
}

bool superMarioBros::SaveMenu::Return()
{
    const bool quit = m_IsTyping || m_IsConfirmChoice;
    CloseMenu();
    
    return quit;
}

sf::Vector2f superMarioBros::SaveMenu::GetSelectorPosition(const diji::GameObject* button) const
{
    const auto& text = button->GetComponent<diji::TextComp>()->GetText();
    const sf::FloatRect bounds = text.getGlobalBounds();

    return sf::Vector2f
    {
        button->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing,
        button->GetRootComponent()->GetWorldPosition().y
    };
}

sf::Vector2f superMarioBros::SaveMenu::GetSelectorPosition(diji::TextComp* text) const
{
    const sf::FloatRect bounds = text->GetText().getGlobalBounds();
    return sf::Vector2f
    {
        text->GetOwner()->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing,
        text->GetOwner()->GetRootComponent()->GetWorldPosition().y
    };
}

void superMarioBros::SaveMenu::UpdateCursorPosition() const
{
    m_FakeCursor->SetObjectPosition(m_LevelText->GetObjectPosition() + sf::Vector2f{ m_LevelNameText->GetText().getGlobalBounds().size.x * 0.5f + m_FakeCursor->GetComponent<diji::TextComp>()->GetText().getGlobalBounds().size.y * 0.5f, 0 });
}

void superMarioBros::SaveMenu::StartTyping()
{
    diji::InputManager::GetInstance().StartTextInput([this](const char32_t character)
    {
        HandleTypedCharacter(character);
    }, { sf::Keyboard::Scancode::Up, sf::Keyboard::Scancode::Down, sf::Keyboard::Scancode::Left, sf::Keyboard::Scancode::Right, sf::Keyboard::Scancode::Escape });
}

void superMarioBros::SaveMenu::HandleTypedCharacter(const char32_t character)
{
    if (character == static_cast<unsigned char>(onScreenKeyboard::OnScreenKeyboardManager::KEY_ENTER))
    {
        CloseMenu();
        return;
    }

    sf::String levelName = m_LevelNameText->GetText().getString();
    if (character == static_cast<unsigned char>(onScreenKeyboard::OnScreenKeyboardManager::KEY_BACKSPACE))
    {
        if (levelName.isEmpty() == false)
            levelName.erase(levelName.getSize() - 1);
    }
    else if (IsAllowedLevelNameCharacter(character) && static_cast<int>(levelName.getSize()) < m_EditorData.levelNameMaxLength)
    {
        levelName += character;
    }

    m_LevelNameText->GetText().setString(levelName);
    UpdateCursorPosition();
}

void superMarioBros::SaveMenu::SaveLevel()
{
    const std::string missingRequirement = LevelEditorManager::GetInstance().GetMissingSaveRequirement();
    if (missingRequirement.empty() == false)
    {
        ShowSaveError(missingRequirement);
        return;
    }

    const std::string levelName = m_LevelNameText->GetText().getString();
    LevelEditorManager::GetInstance().SaveNewMap(levelName, levelName + ".txt");
    OnSaveLevelEvent.Broadcast(levelName);
}

void superMarioBros::SaveMenu::DownloadLevel()
{
#ifdef __EMSCRIPTEN__
    std::string levelName;
    std::string levelFile;
    if (TryCreateLevelFile(levelName, levelFile))
        WebFileBridge::DownloadTextFile(levelName + ".json", levelFile);
#endif
}

void superMarioBros::SaveMenu::UploadLevel()
{
#ifdef __EMSCRIPTEN__
    std::string levelName;
    std::string levelFile;
    if (TryCreateLevelFile(levelName, levelFile) == false)
        return;

    WebFileBridge::UploadLevelFile(levelFile);
    ShowSaveError("Uploading " + levelName + "...");
#endif
}

bool superMarioBros::SaveMenu::TryCreateLevelFile(std::string& levelName, std::string& levelFile)
{
    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    if (levelEditorManager.GetCurrentMapInfo().type != MapType::Level)
    {
        ShowSaveError("Only levels can be shared");
        return false;
    }

    const std::string missingRequirement = levelEditorManager.GetMissingSaveRequirement();
    if (missingRequirement.empty() == false)
    {
        ShowSaveError(missingRequirement);
        return false;
    }

    levelName = m_LevelNameText->GetText().getString();
    try
    {
        levelFile = levelEditorManager.CreateLevelFile(levelName);
    }
    catch (const std::exception&)
    {
        ShowSaveError("Could not create the level file");
        return false;
    }

    return true;
}

void superMarioBros::SaveMenu::LayOutButtonRow(const std::vector<diji::GameObject*>& buttons) const
{
    float totalWidth = m_EditorData.saveMenuItemSpacing * static_cast<float>(buttons.size() - 1);
    for (const diji::GameObject* button : buttons)
        totalWidth += button->GetComponent<diji::TextComp>()->GetText().getGlobalBounds().size.x;

    float left = -totalWidth * 0.5f;
    for (diji::GameObject* button : buttons)
    {
        const float width = button->GetComponent<diji::TextComp>()->GetText().getGlobalBounds().size.x;
        button->SetObjectPosition(sf::Vector2f{ left + width * 0.5f, 0.0f });
        left += width + m_EditorData.saveMenuItemSpacing;
    }
}

void superMarioBros::SaveMenu::ShowSaveError(const std::string& message)
{
    m_SaveErrorText->GetComponent<diji::TextComp>()->GetText().setString(message);
    m_SaveErrorText->SetActive(true);

    diji::TimerManager::GetInstance().ClearTimer(m_SaveErrorTimerHandle);
    m_SaveErrorTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_SaveErrorText->SetActive(false);
    }, m_EditorData.errorMessageDuration);
}
