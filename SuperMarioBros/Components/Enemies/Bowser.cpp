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
#include "Hammer.h"
#include "../Other/LevelObjects/MovingPlatform.h"
#include "../Other/LevelObjects/CastleEnding.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameManager.h"

#include <cmath>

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

    GameManager& gameManager = GameManager::GetInstance();
    if (gameManager.GetActiveFrenzy() == EnemyFrenzy::BowserFlame)
        gameManager.SetActiveFrenzy(EnemyFrenzy::None);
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
    m_LastFireBallHitPtr = nullptr;

    if (m_Paused == false && m_IsDead == false && m_IsFrozen == false)
    {
        FacePlayer();
        UpdatePatrol();
        UpdateJump(deltaTime);

        if (m_Attack != BowserAttack::Hammers)
            UpdateFireBreath(deltaTime);

        if (m_Attack != BowserAttack::Fire)
            UpdateHammers(deltaTime);
    }

    ApplyGravity(deltaTime);
    UpdateHitboxes();
}

void superMarioBros::Bowser::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (other->GetTag() != "fireBall") return;

    TakeFireballHit(other);
}

void superMarioBros::Bowser::SetHead(const diji::GameObject* head)
{
    m_HeadTransformCompPtr = head->GetRootComponent();
    m_HeadColliderCompPtr = head->GetComponent<diji::Collider>();
    GetOwner()->GetComponent<diji::Collider>()->IgnoreCollider(m_HeadColliderCompPtr);
}

void superMarioBros::Bowser::UpdateHitboxes() const
{
    if (m_HeadTransformCompPtr == nullptr) return;

    const float frontDirection = m_IsFacingRight ? 1.0f : -1.0f;
    const float halfWidth = m_BowserData.hitbox.x * 0.5f;
    const float bodyOffsetY = (static_cast<float>(m_BowserData.frameSize.y) - m_BowserData.hitbox.y) * 0.5f;
    m_ColliderCompPtr->SetColliderOffset(sf::Vector2f{ -frontDirection * halfWidth, bodyOffsetY });

    const sf::Vector2f headOffset{ frontDirection * halfWidth, bodyOffsetY - m_BowserData.headRaise };
    m_HeadTransformCompPtr->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + headOffset);
    m_HeadColliderCompPtr->SyncTransform();
}

void superMarioBros::Bowser::FreezeForAxe()
{
    m_IsFrozen = true;
    DropHeldHammers();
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
    const std::vector<float>& breathDelays = m_IsHardMode ? m_BowserData.hardBreathDelays : m_BowserData.breathDelays;
    m_BreathTimer = breathDelays[m_BreathIndex];
    m_BreathIndex = (m_BreathIndex + 1) % breathDelays.size();
}

void superMarioBros::Bowser::FacePlayer()
{
    if (m_PlayerTransformCompPtr == nullptr) return;

    m_IsFacingRight = m_PlayerTransformCompPtr->GetWorldPosition().x > m_TransformCompPtr->GetWorldPosition().x;
    if (m_IsFacingRight)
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

    WorldBuilder::SpawnBowserFire(spawnPosition, targetY, m_IsHardMode ? m_BowserData.hardFireSpeed : m_BowserData.fireSpeed);
}

void superMarioBros::Bowser::UpdateHammers(const float deltaTime)
{
    UpdateHeldHammers(deltaTime);

    if (std::abs(m_ColliderCompPtr->GetVelocity().y) <= 1.0f)
    {
        m_HammerTimer = 0.0f;
        return;
    }

    m_HammerTimer -= deltaTime;
    if (m_HammerTimer > 0.0f) return;

    m_HammerTimer += m_BowserData.hammerThrowInterval;
    if (m_HammerCount >= m_BowserData.maxHammers || diji::RandNumber::GetRandomRangeFloat(0.0f, 1.0f) >= m_BowserData.hammerThrowChance)
        return;

    SpawnHeldHammer();
}

void superMarioBros::Bowser::UpdateHeldHammers(const float deltaTime)
{
    const sf::Vector2f holdPosition = GetHammerHoldPosition();
    for (HeldHammer& heldHammer : m_HeldHammers)
    {
        heldHammer.holdTimer -= deltaTime;
        if (heldHammer.holdTimer <= 0.0f)
            heldHammer.hammer->Throw(m_IsFacingRight);
        else
            heldHammer.hammer->SetHeldPosition(holdPosition);
    }

    std::erase_if(m_HeldHammers, [](const HeldHammer& heldHammer) { return heldHammer.holdTimer <= 0.0f; });
}

void superMarioBros::Bowser::SpawnHeldHammer()
{
    Hammer* hammer = WorldBuilder::SpawnHammer(GetHammerHoldPosition());
    hammer->OnDestroyedEvent.AddListener(this, &Bowser::OnHammerDestroyed);
    ++m_HammerCount;
    m_HeldHammers.push_back(HeldHammer{ .hammer = hammer, .holdTimer = GameData::GetInstance().GetHammerBroData().holdTime });
}

void superMarioBros::Bowser::DropHeldHammers()
{
    for (const HeldHammer& heldHammer : m_HeldHammers)
        heldHammer.hammer->Destroy();

    m_HeldHammers.clear();
}

void superMarioBros::Bowser::OnHammerDestroyed()
{
    --m_HammerCount;
}

sf::Vector2f superMarioBros::Bowser::GetHammerHoldPosition() const
{
    const sf::Vector2f offset{ m_IsFacingRight ? -m_BowserData.hammerHoldOffset.x : m_BowserData.hammerHoldOffset.x, m_BowserData.hammerHoldOffset.y };
    return m_TransformCompPtr->GetWorldPosition() + offset;
}

void superMarioBros::Bowser::TakeFireballHit(const diji::Collider* fireBall)
{
    if (m_IsDead || fireBall == m_LastFireBallHitPtr) return;
    m_LastFireBallHitPtr = fireBall;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_BowserData.hitSound, false);

    ++m_HitsTaken;
    if (m_HitsTaken >= m_BowserData.hitsToKill)
        Kill();
}

void superMarioBros::Bowser::Kill()
{
    m_IsDead = true;
    DropHeldHammers();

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
    if (m_HeadColliderCompPtr != nullptr)
        m_HeadColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);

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
