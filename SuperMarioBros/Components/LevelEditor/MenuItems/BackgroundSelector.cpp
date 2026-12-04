#include "BackgroundSelector.h"

#include "../../../Singletons/LevelEditorManager.h"

bool superMarioBros::BackgroundSelector::ActivateMenu()
{
    const std::string& currentBackground = LevelEditorManager::GetInstance().GetCurrentMapInfo().background;
    for (const auto& [gridPos, background] : m_GridToBackgroundMap)
    {
        if (background == currentBackground)
        {
            SetCurrentGridPos(gridPos);
            break;
        }
    }

    return GridMenuItem::ActivateMenu();
}

bool superMarioBros::BackgroundSelector::Select()
{
    const auto it = m_GridToBackgroundMap.find(GetCurrentGridPos());
    if (it == m_GridToBackgroundMap.end())
        return true;

    LevelEditorManager::GetInstance().SetBackground(it->second);

    return false;
}

bool superMarioBros::BackgroundSelector::IsCellSelectable(const int index) const
{
    return m_GridToBackgroundMap.contains(sf::Vector2i{ index % m_GridWidth, index / m_GridWidth });
}
