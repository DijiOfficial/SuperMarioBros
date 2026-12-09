#include "BlockSelector.h"

#include "Engine/Core/GameObject.h"
#include "../Selector.h"
#include "../../../Singletons/LevelEditorManager.h"

bool superMarioBros::BlockSelector::Select()
{
    if (IsCellSelectable(m_CurrentIndex) == false)
        return true;

    m_Selector->ActivateBackgroundTexture();
    const sf::Vector2i gridPos = GetCurrentGridPos();
    m_Selector->SetFramePosition(gridPos.x, gridPos.y);

    return false;
}

bool superMarioBros::BlockSelector::IsCellSelectable(const int index) const
{
    return m_Selector->IsBlockCell(sf::Vector2i{ index % m_GridWidth, index / m_GridWidth });
}

void superMarioBros::BlockSelector::CopyBlockHoveredPosition() const
{
    m_Selector->ActivateBackgroundTexture();
    const sf::Vector2f& pos = m_Selector->GetOwner()->GetObjectPosition();

    const int row = static_cast<int>(pos.y - 25.0f) / 50;
    const int col = static_cast<int>(pos.x - 25.0f) / 50;
    m_Selector->SelectItemFromTileId(LevelEditorManager::GetInstance().GetLevelInfoAtPos(col, row));
}
