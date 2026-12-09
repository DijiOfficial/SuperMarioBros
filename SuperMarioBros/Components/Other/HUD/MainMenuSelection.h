#pragma once
#include "Engine/Components/Component.h"

#include <vector>

namespace superMarioBros
{
    class MainMenuSelection final : public diji::Component
    {
    public:
        explicit MainMenuSelection(diji::GameObject* ownerPtr, std::vector<diji::GameObject*> optionTexts);
        ~MainMenuSelection() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override;
        
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void MoveSelection(int direction);
        void ConfirmSelection() const;

        static void PlaceCursor(const diji::GameObject* cursor, const diji::GameObject* optionText);

    private:
        void RefreshCursor() const;

        std::vector<diji::GameObject*> m_OptionTexts;
        int m_SelectedIndex = 0;
    };
}
