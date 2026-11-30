#include "StarPower.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Singleton/Helpers.h"

void superMarioBros::StarPower::Init()
{
    BasePowerUp::Init();
    
    m_ColliderCompPtr->SetRestitution(GameData::GetInstance().GetStarData().restitution);
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    m_ColliderCompPtr->SetStaticFriction(0.0f);
    m_ColliderCompPtr->SetMaxVelocity(GameData::GetInstance().GetStarData().maxVelocity);
    m_ColliderCompPtr->SetAffectedByGravity(false);
}

void superMarioBros::StarPower::OnHitEvent(const diji::Collider*, const diji::CollisionInfo& hitInfo)
{
    const sf::Vector2f velocity = m_ColliderCompPtr->GetVelocity();

    if (hitInfo.normal.y < -0.5f)
        m_ColliderCompPtr->SetVelocity(sf::Vector2f{ velocity.x, -GameData::GetInstance().GetStarData().bounceSpeed });
    else if (hitInfo.normal.y > 0.5f)
        m_ColliderCompPtr->SetVelocity(sf::Vector2f{ velocity.x, std::abs(velocity.y) });
    else
        m_Speed = std::abs(m_Speed) * hitInfo.normal.x;
}

void superMarioBros::StarPower::OnAnimationComplete()
{
    const StarData& starData = GameData::GetInstance().GetStarData();

    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Block);
    m_ColliderCompPtr->SetGenerateHitEvents(true);
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ starData.horizontalSpeed, -starData.bounceSpeed });

    m_Speed = starData.horizontalSpeed;
    m_CanMove = true;
    m_Paused = false;
}