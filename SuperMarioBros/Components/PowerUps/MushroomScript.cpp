#include "MushroomScript.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Singleton/TimerManager.h"

void superMarioBros::MushroomScript::HandleBumpedBehavior(const bool IsBumpingLeft, const bool)
{
    if (m_HasBeenBumped) return;
    m_HasBeenBumped = true;

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_HasBeenBumped = false;
    }, 0.067f, false);
    
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0, 0 });
    const MushroomData& mushroomData = GameData::GetInstance().GetMushroomData();
    const sf::Vector2f impulse = IsBumpingLeft ? sf::Vector2f{ -mushroomData.bumpImpulse.x, mushroomData.bumpImpulse.y } : mushroomData.bumpImpulse;
    m_ColliderCompPtr->ApplyImpulse(impulse);
    m_Speed = IsBumpingLeft ? -std::abs(m_Speed) : std::abs(m_Speed);
}

void superMarioBros::MushroomScript::OnAnimationComplete()
{
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Block);
    m_ColliderCompPtr->SetGenerateHitEvents(true);
    m_ColliderCompPtr->SetRestitution(0.0f);
    m_ColliderCompPtr->SetMass(GameData::GetInstance().GetMushroomData().mass);
    m_ColliderCompPtr->SetStaticFriction(GameData::GetInstance().GetMushroomData().staticFriction);
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetTag("powerUp");
    m_Paused = false;
}