#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "MenuItem.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace onScreenKeyboard
{
    class OnScreenKeyboardManager;
}

namespace diji
{
    class TextComp;
}

namespace superMarioBros
{
    class SaveMenu final : public MenuItem
    {
    public:
        using MenuItem::MenuItem;

        void Init() override;
        void Update() override;
        
        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override;
        void Move(const sf::Vector2f& direction, bool isStart) override;
        [[nodiscard]] bool Select() override;
        [[nodiscard]] bool Return() override;

        diji::Event<const std::string&> OnSaveLevelEvent;

    private:
        enum class SaveButton : std::uint8_t
        {
            Save,
            Download,
            Upload,
            Return
        };

        onScreenKeyboard::OnScreenKeyboardManager* m_KeyboardManagerRef = nullptr;
        diji::GameObject* m_ConfirmMenu = nullptr;
        diji::GameObject* m_YesNoMenu = nullptr;
        diji::GameObject* m_LevelText = nullptr;
        diji::GameObject* m_FakeCursor = nullptr;
        diji::GameObject* m_SaveErrorText = nullptr;
        diji::TimerManager::TimerHandle m_SaveErrorTimerHandle = 0;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        diji::TextComp* m_LevelNameText;
        sf::Vector2f m_YesPosition;
        sf::Vector2f m_NoPosition;
        sf::Vector2f m_LevelNamePosition;
        std::vector<SaveButton> m_Buttons;
        std::vector<sf::Vector2f> m_ButtonPositions;
        int m_SelectedButtonIndex = 0;
        bool m_IsEditingLevelName;
        bool m_IsYesSelected = true;
        bool m_IsTyping;
        bool m_IsFirstTimeEditing = true;
        bool m_IsConfirmChoice;


        sf::Vector2f GetSelectorPosition(const diji::GameObject* button) const;
        sf::Vector2f GetSelectorPosition(diji::TextComp* text) const;

        void UpdateCursorPosition() const;
        void StartTyping();
        void HandleTypedCharacter(char32_t character);
        void SaveLevel();
        void DownloadLevel();
        void UploadLevel();
        [[nodiscard]] bool TryCreateLevelFile(std::string& levelName, std::string& levelFile);
        void LayOutButtonRow(const std::vector<diji::GameObject*>& buttons) const;
        void ShowSaveError(const std::string& message);

        bool IsAllowedLevelNameCharacter(const char32_t character) const
        {
            if (character < U' ' || character > U'~')
                return false;

            return std::string_view{ "\\/:*?\"<>|" }.find(static_cast<char>(character)) == std::string_view::npos;
        }
    };
}
