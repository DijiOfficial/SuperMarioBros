#pragma once
#include "Engine/Components/Component.h"

#include <vector>

namespace superMarioBros
{
    class PauseMenu final : public diji::Component
    {
    public:
        explicit PauseMenu(diji::GameObject* ownerPtr, std::vector<diji::GameObject*> optionTexts, diji::GameObject* cursor);
        ~PauseMenu() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override;
        
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void Open();
        void Continue() const;
        void ConfirmSelection();
        void MoveSelection(int direction);
        void PressConfirmButton();
        void ReleaseConfirmButton();

    private:
        enum class Option
        {
            Continue,
            ReturnToMenu,
        };

        void SetMenuVisible(bool isVisible) const;

        std::vector<diji::GameObject*> m_OptionTexts;
        diji::GameObject* m_Cursor = nullptr;
        int m_SelectedIndex = 0;
        bool m_IsConfirmButtonPressedWhilePaused = false;
    };
}
