#include "VineBlock.h"

#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "../../Other/LevelObjects/Vine.h"
#include "../../../Singletons/GameData.h"

void superMarioBros::VineBlock::OnAnimationEnd()
{
    const float halfTile = GameData::GetInstance().GetWorldData().tileSize * 0.5f;
    const sf::Vector2f blockCenter = m_TransformCompPtr->GetWorldPosition();

    const diji::Transform* worldTransform = m_TransformCompPtr->GetParent();
    (void)Vine::SpawnVine(worldTransform != nullptr ? worldTransform->GetGameObject() : nullptr, sf::Vector2f{ blockCenter.x, blockCenter.y - halfTile }, m_WarpTargetMap);
}
