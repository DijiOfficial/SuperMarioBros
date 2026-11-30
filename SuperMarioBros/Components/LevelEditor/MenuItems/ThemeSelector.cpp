#include "ThemeSelector.h"

#include "../../../Singletons/LevelEditorManager.h"

bool superMarioBros::ThemeSelector::ActivateMenu()
{
    const AreaTheme currentTheme = LevelEditorManager::GetInstance().GetCurrentMapInfo().theme;
    for (const auto& [gridPos, theme] : m_GridToThemeMap)
    {
        if (theme == currentTheme)
        {
            SetCurrentGridPos(gridPos);
            break;
        }
    }

    return GridMenuItem::ActivateMenu();
}

bool superMarioBros::ThemeSelector::Select()
{
    const auto it = m_GridToThemeMap.find(GetCurrentGridPos());
    if (it == m_GridToThemeMap.end())
        return true;

    LevelEditorManager::GetInstance().SetTheme(it->second);
    return false;
}

bool superMarioBros::ThemeSelector::IsCellSelectable(const int index) const
{
    return m_GridToThemeMap.contains(sf::Vector2i{ index % m_GridWidth, index / m_GridWidth });
}
