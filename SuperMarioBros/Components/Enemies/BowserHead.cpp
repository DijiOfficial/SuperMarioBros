#include "BowserHead.h"

#include "Engine/Collision/Collider.h"
#include "Bowser.h"

void superMarioBros::BowserHead::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "fireBall") return;

    m_BowserCompPtr->TakeFireballHit(other);
}
