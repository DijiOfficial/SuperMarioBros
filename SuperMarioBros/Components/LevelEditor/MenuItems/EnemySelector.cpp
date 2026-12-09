#include "EnemySelector.h"

#include "Engine/Core/GameObject.h"
#include "../Selector.h"

bool superMarioBros::EnemySelector::Select()
{
    if (IsCellSelectable(m_CurrentIndex) == false)
        return true;

    m_Selector->ActivateBackgroundTexture();
    m_Selector->SelectEnemy(GetCurrentGridPos());

    return false;
}

bool superMarioBros::EnemySelector::IsCellSelectable(const int index) const
{
    return m_Selector->IsEnemyCell(sf::Vector2i{ index % m_GridWidth, index / m_GridWidth });
}
