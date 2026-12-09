#include "FireBall.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/AutoDestroy.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Singletons/GameData.h"
#include "../../Singletons/GameManager.h"

namespace diji
{
    class SpriteRenderComponent;
}

superMarioBros::FireBall::FireBall(diji::GameObject* ownerPtr, diji::Collider* owner, const bool isGoingRight)
    : Component{ ownerPtr }
    , m_PlayerCollider{ owner }
    , m_IsGoingRight{ isGoingRight }
{
}

void superMarioBros::FireBall::Init()
{
    m_CameraPtr = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    
    const FireBallData& fireBallData = GameData::GetInstance().GetFireBallData();
    const auto collider = GetOwner()->GetComponent<diji::Collider>();
    collider->ApplyImpulse(sf::Vector2f{ m_IsGoingRight ? fireBallData.launchImpulse.x : -fireBallData.launchImpulse.x, fireBallData.launchImpulse.y });
    collider->SetRestitution(fireBallData.restitution);
    collider->SetMass(fireBallData.mass);
    collider->SetStaticFriction(0.0f);
    collider->SetKineticFriction(0.0f);
    collider->SetMaxVelocity(fireBallData.maxVelocity);
    collider->SetGenerateHitEvents(true);
    collider->SetTag("fireBall");

    collider->IgnoreCollider(m_PlayerCollider);
    m_PlayerCollider = nullptr;
}

void superMarioBros::FireBall::LateUpdate()
{
    if (m_CameraPtr->GetViewBounds().findIntersection(m_ColliderCompPtr->GetAABB())) return;

    Destroy();
}

void superMarioBros::FireBall::OnDestroy()
{
    GameManager::GetInstance().FireballRemoved();
}

void superMarioBros::FireBall::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo)
{
    if (diji::Helpers::isZero(hitInfo.normal.x) && other->GetTag() != "enemy" && other->GetTag() != "koopa" && other->GetTag() != "bowser" && other->GetTag() != "spiny")
        return;

    SpawnVFX();
}

void superMarioBros::FireBall::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "plant" && other->GetTag() != "enemy" && other->GetTag() != "bowser")
        return;

    SpawnVFX();
}

void superMarioBros::FireBall::SpawnVFX() const
{
    Destroy();

    auto explosion = std::make_unique<diji::GameObject>();
    explosion->SetObjectPosition(sf::Vector2f{ 300, 200 });
    explosion->AddComponent<diji::SpriteRenderComponent>("graphics/explosion.png", sf::Vector2i{ 50,50 }, 4, 0.035f);
    explosion->GetComponent<diji::SpriteRenderComponent>()->SetLooping(false);
    explosion->AddComponent<diji::AutoDestroy>(1.0f);
    diji::SceneManager::GetInstance().SpawnGameObject("Y_fireBallExplosion", std::move(explosion), GetOwner()->GetRootComponent()->GetWorldPosition());
}
