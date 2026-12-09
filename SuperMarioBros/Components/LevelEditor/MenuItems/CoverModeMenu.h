#pragma once
#include "MenuItem.h"

namespace diji
{
    class TextureComp;
}

namespace superMarioBros
{
    class CoverModeMenu final : public MenuItem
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

        void RefreshIcon() const;
    };
}
