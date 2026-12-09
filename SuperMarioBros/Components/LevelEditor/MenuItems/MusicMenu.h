#pragma once
#include "MenuItem.h"

#include <memory>
#include <string>
#include <vector>

namespace superMarioBros
{
    class MusicMenu final : public MenuItem
    {
    public:
        using MenuItem::MenuItem;

        void Init() override;

        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override;
        void Move(const sf::Vector2f& direction, bool isStart) override;
        [[nodiscard]] bool Select() override;

    private:
        struct MusicEntry
        {
            std::string name;
            std::string file;
            const diji::GameObject* textObject = nullptr;
            sf::Vector2f arrowPosition{};
        };

        std::unique_ptr<diji::GameObject> m_TextTemplateUPtr = nullptr;
        std::vector<MusicEntry> m_Entries;
        int m_SelectedIndex = 0;

        void ClearEntries();
    };
}
