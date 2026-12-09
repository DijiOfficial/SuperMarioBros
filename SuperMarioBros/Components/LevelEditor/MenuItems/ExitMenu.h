#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "MenuItem.h"

#include <memory>

namespace superMarioBros
{
    class ExitMenu final : public MenuItem
    {
    public:
        using MenuItem::MenuItem;

        void Init() override;

        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override {}
        void Move(const sf::Vector2f&, bool) override {}
        [[nodiscard]] bool Select() override { return false; }

    private:
        std::unique_ptr<diji::GameObject> m_TextTemplateUPtr = nullptr;
        diji::GameObject* m_ConfirmText = nullptr;
        diji::TimerManager::TimerHandle m_ConfirmTimerHandle = 0;
        bool m_IsWaitingForConfirm = false;
    };
}
