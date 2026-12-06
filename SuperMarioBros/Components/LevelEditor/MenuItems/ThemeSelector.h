#pragma once
#include "GridMenuItem.h"
#include "../../../Helpers/LevelData.h"
#include "../../../Helpers/Vector2iHash.h"

#include <unordered_map>

namespace superMarioBros
{
    class ThemeSelector final : public GridMenuItem
    {
    public:
        using GridMenuItem::GridMenuItem;

        [[nodiscard]] bool ActivateMenu() override;
        [[nodiscard]] bool Select() override;

    private:
        const std::unordered_map<sf::Vector2i, AreaTheme, Vector2iHash> m_GridToThemeMap =
        {
            { {0, 0}, AreaTheme::Overworld },
            { {1, 0}, AreaTheme::Underground },
            { {2, 0}, AreaTheme::Castle },
            { {3, 0}, AreaTheme::Water },
            { {4, 0}, AreaTheme::Night },
        };

        [[nodiscard]] bool IsCellSelectable(int index) const override;
    };
}
