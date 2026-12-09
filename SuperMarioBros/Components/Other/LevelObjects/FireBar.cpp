#include "FireBar.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Player/PlayerCharacter.h"

#include <cmath>
#include <numbers>

superMarioBros::FireBar::FireBar(diji::GameObject* ownerPtr, const bool isClockwise, const bool isFast)
    : Component{ ownerPtr }
{
    const float revolutionTime = isFast ? m_FireBarData.fastRevolutionTime : m_FireBarData.normalRevolutionTime;
    m_AngularSpeed = 2.0f * std::numbers::pi_v<float> / revolutionTime * (isClockwise ? 1.0f : -1.0f);
    m_Angle = m_FireBarData.startAngle * std::numbers::pi_v<float> / 180.0f;
}

void superMarioBros::FireBar::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::FireBar::Start()
{
    if (const diji::GameObject* camera = diji::SceneManager::GetInstance().GetMainCamera())
        m_CameraCompPtr = camera->GetComponent<diji::Camera>();

    if (const diji::GameObject* player = diji::SceneManager::GetInstance().GetGameObject("X_PlayerChar"))
    {
        m_PlayerCharacterCompPtr = player->GetComponent<PlayerCharacter>();
        m_PlayerColliderCompPtr = player->GetComponent<diji::Collider>();
    }
}

void superMarioBros::FireBar::AddSegment(diji::Transform* segmentTransformCompPtr)
{
    m_SegmentTransformCompPtrs.push_back(segmentTransformCompPtr);
    UpdateSegmentPositions();
}

void superMarioBros::FireBar::FixedUpdate()
{
    const bool canHurtPlayer = m_PlayerCharacterCompPtr != nullptr && m_PlayerCharacterCompPtr->GetOwner()->IsActive();
    if (canHurtPlayer && m_PlayerCharacterCompPtr->IsDeadOrPaused())
        return;

    if (canHurtPlayer && m_IsActivated == false)
        m_IsActivated = IsNearScreen();

    if (canHurtPlayer == false || m_IsActivated)
    {
        m_Angle = std::fmod(m_Angle + m_AngularSpeed * diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime(), 2.0f * std::numbers::pi_v<float>);
        UpdateSegmentPositions();
    }

    if (canHurtPlayer)
        CheckPlayerHit();
}

bool superMarioBros::FireBar::IsNearScreen() const
{
    if (m_CameraCompPtr == nullptr)
        return true;

    const sf::View& view = m_CameraCompPtr->GetCameraView();
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    const float activationX = view.getCenter().x + view.getSize().x * 0.5f + worldData.objectActivationDistance * worldData.tileSize;
    return m_TransformCompPtr->GetWorldPosition().x <= activationX;
}

void superMarioBros::FireBar::UpdateSegmentPositions() const
{
    const sf::Vector2f center = m_TransformCompPtr->GetWorldPosition();
    const sf::Vector2f direction{ std::cos(m_Angle), std::sin(m_Angle) };

    for (size_t index = 0; index < m_SegmentTransformCompPtrs.size(); ++index)
        m_SegmentTransformCompPtrs[index]->SetWorldPosition(center + direction * (m_FireBarData.segmentSpacing * static_cast<float>(index)));
}

void superMarioBros::FireBar::CheckPlayerHit() const
{
    const sf::Vector2f hitboxSize{ m_FireBarData.hitboxSize, m_FireBarData.hitboxSize };
    const sf::FloatRect playerAABB = m_PlayerColliderCompPtr->GetAABB();

    for (diji::Transform* segmentTransform : m_SegmentTransformCompPtrs)
    {
        const sf::FloatRect segmentArea{ segmentTransform->GetWorldPosition() - hitboxSize * 0.5f, hitboxSize };
        if (playerAABB.findIntersection(segmentArea).has_value() == false)
            continue;

        m_PlayerCharacterCompPtr->HitByHazard();
        return;
    }
}
