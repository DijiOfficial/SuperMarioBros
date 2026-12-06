#include "Bowser.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "BowserFire.h"
#include "../Other/LevelObjects/MovingPlatform.h"
#include "../Other/LevelObjects/CastleEnding.h"
#include "../../Singletons/GameManager.h"

#include <cmath>
#include <memory>

void superMarioBros::Bowser::Init()
{
    BaseEnemy::Init();

    m_HomePosition = m_TransformCompPtr->GetWorldPosition();
    m_PatrolRange = PickRandom(m_BowserData.patrolRanges);
    m_JumpTimer = PickRandom(m_BowserData.jumpIntervals);
    m_BreathTimer = m_BowserData.firstBreathDelay;
}

void superMarioBros::Bowser::OnEnable()
{
    IgnoreMovingPlatforms();
}

void superMarioBros::Bowser::Start()
{
    BaseEnemy::Start();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayerTransformCompPtr = player->GetRootComponent();
}

void superMarioBros::Bowser::FixedUpdate()
{
    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();

    if (m_Paused == false && m_IsDead == false && m_IsFrozen == false)
    {
        FacePlayer();
        UpdatePatrol();
        UpdateJump(deltaTime);
        UpdateFireBreath(deltaTime);
    }

    ApplyGravity(deltaTime);
}

void superMarioBros::Bowser::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_IsDead || other->GetTag() != "fireBall") return;

    TakeFireballHit();
}

void superMarioBros::Bowser::FreezeForAxe()
{
    m_IsFrozen = true;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, m_ColliderCompPtr->GetVelocity().y });
    m_SpriteRenderCompPtr->Pause();
}

void superMarioBros::Bowser::ApplyGravity(const float deltaTime) const
{
    const float gravity = GameData::GetInstance().GetWorldData().gravity.y * m_BowserData.gravityScale;
    const sf::Vector2f velocity = m_ColliderCompPtr->GetVelocity();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ velocity.x, velocity.y + gravity * deltaTime });
}

void superMarioBros::Bowser::IgnoreMovingPlatforms() const
{
    const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject();
    if (world == nullptr) return;

    for (const diji::Transform* childTransform : world->GetRootComponent()->GetChildren())
    {
        const diji::GameObject* child = childTransform->GetGameObject();
        if (child->GetComponent<MovingPlatform>() == nullptr)
            continue;

        if (const diji::Collider* platformCollider = child->GetComponent<diji::Collider>())
            m_ColliderCompPtr->IgnoreCollider(platformCollider);
    }
}

void superMarioBros::Bowser::UpdatePatrol()
{
    const float x = m_TransformCompPtr->GetWorldPosition().x;
    if (m_IsMovingLeft && x <= m_HomePosition.x - m_PatrolRange)
    {
        m_IsMovingLeft = false;
    }
    else if (m_IsMovingLeft == false && x >= m_HomePosition.x)
    {
        m_IsMovingLeft = true;
        m_PatrolRange = PickRandom(m_BowserData.patrolRanges);
    }

    const float speed = m_IsMovingLeft ? -m_BowserData.walkSpeed : m_BowserData.walkSpeed;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ speed, m_ColliderCompPtr->GetVelocity().y });
}

void superMarioBros::Bowser::UpdateJump(const float deltaTime)
{
    m_JumpTimer -= deltaTime;
    if (m_JumpTimer > 0.0f) return;

    m_JumpTimer = PickRandom(m_BowserData.jumpIntervals);
    if (std::abs(m_ColliderCompPtr->GetVelocity().y) > 1.0f)
        return;

    const float jumpSpeed = std::sqrt(2.0f * GameData::GetInstance().GetWorldData().gravity.y * m_BowserData.gravityScale * m_BowserData.jumpHeight);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, -jumpSpeed });
}

void superMarioBros::Bowser::UpdateFireBreath(const float deltaTime)
{
    m_BreathTimer -= deltaTime;
    if (m_IsMouthOpen == false && m_BreathTimer <= m_BowserData.mouthOpenTime)
        SetMouthOpen(true);

    if (m_BreathTimer > 0.0f) return;

    BreatheFire();
    SetMouthOpen(false);
    m_BreathTimer = m_BowserData.breathDelays[m_BreathIndex];
    m_BreathIndex = (m_BreathIndex + 1) % m_BowserData.breathDelays.size();
}

void superMarioBros::Bowser::FacePlayer() const
{
    if (m_PlayerTransformCompPtr == nullptr) return;

    if (m_PlayerTransformCompPtr->GetWorldPosition().x > m_TransformCompPtr->GetWorldPosition().x)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::Bowser::SetMouthOpen(const bool isMouthOpen)
{
    m_IsMouthOpen = isMouthOpen;
    m_SpriteRenderCompPtr->SetStartingFrameX(isMouthOpen ? 2 : 0);
    m_SpriteRenderCompPtr->UpdateFrame();
}

void superMarioBros::Bowser::BreatheFire() const
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BowserData.fireSound, false);

    const float targetY = m_HomePosition.y + PickRandom(m_BowserData.fireHeights);
    sf::Vector2f spawnPosition = m_TransformCompPtr->GetWorldPosition() + m_BowserData.fireSpawnOffset;
    if (IsOnScreen() == false)
    {
        const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
        spawnPosition = sf::Vector2f{ view.getCenter().x + view.getSize().x * 0.5f + m_BowserData.offscreenFireMargin, targetY };
    }

    auto fire = std::make_unique<diji::GameObject>();
    fire->SetObjectPosition(spawnPosition);
    fire->AddComponent<diji::SpriteRenderComponent>(m_BowserData.fireTexture, m_BowserData.fireFrameSize, m_BowserData.fireFrameCount, m_BowserData.fireFrameDuration);
    fire->AddComponent<BowserFire>(targetY);
    fire->SetRenderLayer(GameData::GetInstance().GetWorldData().enemyRenderLayer);

    const diji::GameObject* fireObject = diji::SceneManager::GetInstance().SpawnGameObject("bowserFire", std::move(fire), spawnPosition);
    if (const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject())
        fireObject->AttachToObject(world, true);
}

void superMarioBros::Bowser::TakeFireballHit()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BowserData.hitSound, false);

    ++m_HitsTaken;
    if (m_HitsTaken >= m_BowserData.hitsToKill)
        Die();
}

void superMarioBros::Bowser::Die()
{
    m_IsDead = true;

    m_SpriteRenderCompPtr->SetTexture(m_DeathTexture);
    m_SpriteRenderCompPtr->SetFrameSize(m_DeathFrameSize);
    m_SpriteRenderCompPtr->SetStartingFrame(m_DeathFrame.x, m_DeathFrame.y);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->Pause();
    m_SpriteRenderCompPtr->UpdateFrame();
    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));

    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    m_ColliderCompPtr->ApplyImpulse(m_BowserData.deathImpulse);

    const std::string points = std::to_string(m_BowserData.killPoints);
    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), points);
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_BowserData.killPoints);

    if (const diji::GameObject* axe = diji::SceneManager::GetInstance().GetGameObject("E_axe"))
    {
        if (auto* castleEnding = axe->GetComponent<CastleEnding>())
            castleEnding->SetBowserDefeated();
    }
}

float superMarioBros::Bowser::PickRandom(const std::vector<float>& values)
{
    return values[static_cast<size_t>(diji::RandNumber::GetRandomRangeInt(0, static_cast<int>(values.size()) - 1))];
}

bool superMarioBros::Bowser::IsOnScreen() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float halfWidth = view.getSize().x * 0.5f + static_cast<float>(m_BowserData.frameSize.x) * 0.5f;
    return std::abs(m_TransformCompPtr->GetWorldPosition().x - view.getCenter().x) <= halfWidth;
}
