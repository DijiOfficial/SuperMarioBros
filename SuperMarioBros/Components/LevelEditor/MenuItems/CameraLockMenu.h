#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "MenuItem.h"

#include <memory>
#include <string>

namespace diji
{
    class TextureComp;
}

namespace superMarioBros
{
    class CameraLockMenu final : public MenuItem
    {
    public:
        using MenuItem::MenuItem;

        void Init() override;

        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override {}
        void Move(const sf::Vector2f&, bool) override {}
        [[nodiscard]] bool Select() override { return false; }

    private:
        diji::TextureComp* m_TextureCompPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_TextTemplateUPtr = nullptr;
        diji::GameObject* m_ErrorText = nullptr;
        diji::TimerManager::TimerHandle m_ErrorTimerHandle = 0;

        void RefreshIcon() const;
        void ShowError(const std::string& message);
    };
}
