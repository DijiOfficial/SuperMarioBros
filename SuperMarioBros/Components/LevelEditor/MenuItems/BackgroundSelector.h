#pragma once
#include "GridMenuItem.h"
#include "../../../Helpers/Vector2iHash.h"

#include <string>
#include <unordered_map>

namespace superMarioBros
{
    class BackgroundSelector final : public GridMenuItem
    {
    public:
        using GridMenuItem::GridMenuItem;

        [[nodiscard]] bool ActivateMenu() override;
        [[nodiscard]] bool Select() override;
        [[nodiscard]] bool IsCellSelectable(int index) const override;

    private:
        const std::unordered_map<sf::Vector2i, std::string, Vector2iHash> m_GridToBackgroundMap =
        {
            { {0, 0}, "background.png" },
            { {1, 0}, "black" },
            { {2, 0}, "backgroundClouds.png" },
            { {3, 0}, "backgroundCastle.png" },
            { {4, 0}, "backgroundTrees.png" },
            { {0, 1}, "blue" },
            { {5, 0}, "backgroundWater.png" },
            { {4, 1}, "backgroundTreesSnow.png" },
            { {2, 1}, "backgroundCloudsNight.png" },
            { {5, 1}, "backgroundTreesSnowDay.png" },
            { {1, 1}, "backgroundNight.png" },
            { {3, 1}, "backgroundCloudsCastle.png" },
        };
    };
}
