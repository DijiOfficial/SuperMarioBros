#include "Lakitu.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Collision/PhysicsWorld.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "Spiny.h"
#include "../../Helpers/WorldBuilder.h"
#include "../../Singletons/GameManager.h"

#include <algorithm>
#include <cmath>
#include <string>

void superMarioBros::Lakitu::Start()
{
    BaseEnemy::Start();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
        m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();

    m_LastCameraX = GetCameraCenterX();
    UpdateFacing();
}

void superMarioBros::Lakitu::FixedUpdate()
{
    if (m_Paused) return;

    const float deltaTime = diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    switch (m_State)
    {
    case LakituState::Starting:
        if (GameManager::GetInstance().GetActiveFrenzy() != EnemyFrenzy::None)
        {
            Destroy();
            return;
        }

        GameManager::GetInstance().SetActiveFrenzy(EnemyFrenzy::Lakitu);
        m_State = LakituState::Hovering;
        m_LastCameraX = GetCameraCenterX();
        UpdateHovering(deltaTime);
        break;
    case LakituState::Hovering:
        UpdateHovering(deltaTime);
        break;
    case LakituState::Fleeing:
        UpdateFleeing(deltaTime);
        break;
    case LakituState::Dead:
        UpdateDead(deltaTime);
        break;
    case LakituState::WaitingToRespawn:
        UpdateWaitingToRespawn(deltaTime);
        break;
    }
}

void superMarioBros::Lakitu::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_Paused || m_IsDead) return;

    if (other->GetTag() == "fireBall")
        Kill(other->GetPosition().x > m_TransformCompPtr->GetWorldPosition().x);
}

void superMarioBros::Lakitu::HandleStomp(const diji::Collider* other, const std::string& score)
{
    if (other != m_ColliderCompPtr || m_IsDead) return;

    Kill(0.0f);
    SpawnPointsText(score);
}

void superMarioBros::Lakitu::HandleBumpedBehavior(const bool isBumpingLeft, const bool addPoints)
{
    Kill(isBumpingLeft, addPoints);
}

void superMarioBros::Lakitu::Kill(const bool, const bool addPoints)
{
    if (m_IsDead) return;

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_kick.wav", false);
    Kill(-m_LakituData.deathBumpSpeed);

    if (addPoints == false) return;

    GameManager::SpawnPointsText(m_TransformCompPtr->GetWorldPosition(), std::to_string(m_LakituData.points));
    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(m_LakituData.points);
}

void superMarioBros::Lakitu::UpdateHovering(const float deltaTime)
{
    if (IsFrenzyActive() == false)
    {
        m_State = LakituState::Fleeing;
        m_IsMovingRight = false;
        SetDucking(false);
        UpdateFacing();
        return;
    }

    UpdateMovement(deltaTime);
    UpdateThrowing(deltaTime);
}

void superMarioBros::Lakitu::UpdateMovement(const float deltaTime)
{
    const float cameraX = GetCameraCenterX();
    m_CameraSampleTimer += deltaTime;
    if (diji::Helpers::isZero(cameraX - m_LastCameraX) == false)
    {
        m_CameraSpeed = (cameraX - m_LastCameraX) / m_CameraSampleTimer;
        m_CameraSampleTimer = 0.0f;
        m_LastCameraX = cameraX;
    }
    else if (m_CameraSampleTimer > m_LakituData.scrollSampleTimeout)
        m_CameraSpeed = 0.0f;

    if (m_PlayerColliderCompPtr == nullptr) return;

    const float difference = m_TransformCompPtr->GetWorldPosition().x - m_PlayerColliderCompPtr->GetPosition().x;
    const bool isPlayerRight = difference < 0.0f;
    const float distance = std::min(std::abs(difference), m_LakituData.maxDistance);

    if (std::abs(difference) >= m_LakituData.maxDistance && isPlayerRight != m_IsMovingRight)
    {
        if (m_IsMovingRight)
        {
            m_MoveSpeed -= m_LakituData.turnDeceleration * deltaTime;
            if (m_MoveSpeed > 0.0f)
            {
                MoveBy(sf::Vector2f{ m_MoveSpeed, 0.0f }, deltaTime);
                return;
            }
        }

        m_IsMovingRight = isPlayerRight;
        UpdateFacing();
    }

    m_MoveSpeed = CalculateSpeed(distance, m_CameraSpeed, isPlayerRight);
    MoveBy(sf::Vector2f{ m_IsMovingRight ? m_MoveSpeed : -m_MoveSpeed, 0.0f }, deltaTime);
}

void superMarioBros::Lakitu::UpdateThrowing(const float deltaTime)
{
    m_ThrowTimer -= deltaTime;
    SetDucking(m_ThrowTimer <= m_LakituData.duckTime);
    if (m_ThrowTimer > 0.0f) return;

    m_ThrowTimer += m_LakituData.throwInterval;
    SetDucking(false);

    if (m_SpinyCount >= m_LakituData.maxSpinies || m_PlayerColliderCompPtr == nullptr) return;
    if (diji::PhysicsWorld::Bottom(m_PlayerColliderCompPtr->GetAABB()) < m_LakituData.throwMinPlayerBottom) return;

    ThrowSpinyEgg();
}

void superMarioBros::Lakitu::UpdateFleeing(const float deltaTime) const
{
    MoveBy(sf::Vector2f{ -m_LakituData.fleeSpeed, 0.0f }, deltaTime);

    const float right = m_TransformCompPtr->GetWorldPosition().x + static_cast<float>(m_LakituData.frameSize.x) * 0.5f;
    if (right < GetCameraBounds().position.x - m_LakituData.despawnMargin)
        Destroy();
}

void superMarioBros::Lakitu::UpdateDead(const float deltaTime)
{
    m_RespawnTimer -= deltaTime;
    m_VerticalSpeed = std::min(m_VerticalSpeed + m_LakituData.deathGravity * deltaTime, m_LakituData.deathMaxFallSpeed);
    MoveBy(sf::Vector2f{ 0.0f, m_VerticalSpeed }, deltaTime);

    const sf::FloatRect cameraBounds = GetCameraBounds();
    const float top = m_TransformCompPtr->GetWorldPosition().y - static_cast<float>(m_LakituData.frameSize.y) * 0.5f;
    if (top < cameraBounds.position.y + cameraBounds.size.y) return;

    if (IsFrenzyActive() == false)
    {
        Destroy();
        return;
    }

    m_SpriteRenderCompPtr->DisableRender();
    m_State = LakituState::WaitingToRespawn;
}

void superMarioBros::Lakitu::UpdateWaitingToRespawn(const float deltaTime)
{
    if (IsFrenzyActive() == false)
    {
        Destroy();
        return;
    }

    m_RespawnTimer -= deltaTime;
    if (m_RespawnTimer <= 0.0f)
        Respawn();
}

void superMarioBros::Lakitu::ThrowSpinyEgg()
{
    const sf::Vector2f position = m_TransformCompPtr->GetWorldPosition();
    const float top = position.y - static_cast<float>(m_LakituData.frameSize.y) * 0.5f;
    const float eggHalfHeight = static_cast<float>(GameData::GetInstance().GetSpinyData().frameSize.y) * 0.5f;

    Spiny* spiny = WorldBuilder::SpawnSpinyEgg(sf::Vector2f{ position.x, top + m_LakituData.eggOffsetY + eggHalfHeight });
    spiny->OnDestroyedEvent.AddListener(this, &Lakitu::OnSpinyDestroyed);
    ++m_SpinyCount;
}

void superMarioBros::Lakitu::OnSpinyDestroyed()
{
    --m_SpinyCount;
}

void superMarioBros::Lakitu::Respawn()
{
    const sf::FloatRect cameraBounds = GetCameraBounds();
    const sf::Vector2f position{ cameraBounds.position.x + cameraBounds.size.x + m_LakituData.respawnOffsetX, m_LakituData.respawnTop + static_cast<float>(m_LakituData.frameSize.y) * 0.5f };

    m_TransformCompPtr->SetWorldRotation(sf::degrees(0.0f));
    m_TransformCompPtr->SetWorldPosition(position);
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    if (m_PlayerColliderCompPtr != nullptr)
        m_PlayerColliderCompPtr->StopIgnoringCollider(m_ColliderCompPtr);
    m_SpriteRenderCompPtr->EnableRender();
    m_SpriteRenderCompPtr->Play();

    m_IsDead = false;
    m_State = LakituState::Hovering;
    m_IsMovingRight = false;
    m_MoveSpeed = 0.0f;
    m_VerticalSpeed = 0.0f;
    m_ThrowTimer = m_LakituData.throwInterval;
    m_LastCameraX = GetCameraCenterX();
    m_CameraSpeed = 0.0f;
    m_CameraSampleTimer = 0.0f;
    UpdateFacing();
}

void superMarioBros::Lakitu::Kill(const float verticalSpeed)
{
    SetDucking(false);
    m_IsDead = true;
    m_State = LakituState::Dead;
    m_VerticalSpeed = verticalSpeed;
    m_RespawnTimer = m_LakituData.respawnDelay;
    m_TransformCompPtr->SetWorldRotation(sf::degrees(180.0f));
    m_SpriteRenderCompPtr->Pause();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
}

void superMarioBros::Lakitu::SetDucking(const bool isDucking)
{
    if (isDucking == m_IsDucking) return;

    m_IsDucking = isDucking;
    m_SpriteRenderCompPtr->SetStartingFrame(isDucking ? m_LakituData.duckFrame : m_LakituData.normalFrame, 0);
    m_SpriteRenderCompPtr->SetTotalAnimationFrames(1);
    m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
    m_SpriteRenderCompPtr->UpdateFrame();
}

void superMarioBros::Lakitu::UpdateFacing() const
{
    if (m_IsMovingRight)
        m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    else
        m_SpriteRenderCompPtr->SetSpriteLookingRight();
}

void superMarioBros::Lakitu::MoveBy(const sf::Vector2f& velocity, const float deltaTime) const
{
    m_TransformCompPtr->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + velocity * deltaTime);
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SetVelocity(velocity);
}

float superMarioBros::Lakitu::CalculateSpeed(const float distance, const float cameraSpeed, const bool isBehindPlayer) const
{
    size_t speedIndex = 0;
    const float playerSpeed = std::abs(m_PlayerColliderCompPtr->GetVelocity().x);
    if (m_IsMovingRight && diji::Helpers::isZero(playerSpeed) == false && cameraSpeed > 0.0f)
    {
        speedIndex = 1;
        if (playerSpeed >= m_LakituData.runningSpeedThreshold && cameraSpeed >= m_LakituData.fastScrollSpeed)
            speedIndex = 2;
    }

    speedIndex = std::min(speedIndex, m_LakituData.baseSpeeds.size() - 1);
    const float distanceSteps = std::floor(distance / m_LakituData.distanceStep);
    const float speed = m_LakituData.baseSpeeds[speedIndex] - m_LakituData.speedStep * (1.0f + distanceSteps);
    if (speedIndex > 0 && isBehindPlayer)
        return speed * m_LakituData.catchUpSpeedMultiplier;

    return speed;
}

bool superMarioBros::Lakitu::IsFrenzyActive() const
{
    return GameManager::GetInstance().GetActiveFrenzy() == EnemyFrenzy::Lakitu;
}

float superMarioBros::Lakitu::GetCameraCenterX() const
{
    return diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView().getCenter().x;
}

sf::FloatRect superMarioBros::Lakitu::GetCameraBounds() const
{
    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    return sf::FloatRect{ view.getCenter() - view.getSize() * 0.5f, view.getSize() };
}
