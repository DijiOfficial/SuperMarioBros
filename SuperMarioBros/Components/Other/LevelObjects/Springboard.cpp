#include "Springboard.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/IInterface.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../../Interfaces/ISpringBouncable.h"

#include <cmath>

void superMarioBros::Springboard::Init()
{
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_SpriteRenderCompPtr = GetOwner()->GetComponent<diji::SpriteRenderComponent>();
}

void superMarioBros::Springboard::FixedUpdate()
{
    if (m_RiderPtr == nullptr) return;

    m_StepTimer += diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime();
    if (m_StepTimer < m_SpringboardData.stepDuration)
        return;

    m_StepTimer -= m_SpringboardData.stepDuration;
    ++m_StepIndex;
    if (m_StepIndex >= m_SpringboardData.stepOffsets.size())
    {
        Launch();
        return;
    }

    ApplyStep();
}

void superMarioBros::Springboard::TryStartBounce(const diji::GameObject* rider)
{
    if (m_RiderPtr != nullptr) return;

    auto* springBounceable = diji::InterfaceRegistry::GetInterface<ISpringBouncable>(rider);
    if (springBounceable == nullptr) return;

    m_RiderPtr = springBounceable;
    m_StepIndex = 0;
    m_StepTimer = 0.0f;

    m_RiderPtr->OnSpringLanded(m_ColliderCompPtr);
    ApplyStep();
}

void superMarioBros::Springboard::ApplyStep() const
{
    m_SpriteRenderCompPtr->SetStartingFrameX(m_SpringboardData.stepFrames[m_StepIndex]);
    m_SpriteRenderCompPtr->UpdateFrame();

    const bool isSuperJumpWindow = static_cast<int>(m_StepIndex) >= m_SpringboardData.superJumpFirstStep;
    m_RiderPtr->OnSpringMoved(m_SpringboardData.stepOffsets[m_StepIndex], isSuperJumpWindow);
}

void superMarioBros::Springboard::Launch()
{
    ISpringBouncable* rider = m_RiderPtr;
    m_RiderPtr = nullptr;

    m_SpriteRenderCompPtr->SetStartingFrameX(0);
    m_SpriteRenderCompPtr->UpdateFrame();

    rider->LaunchFromSpring(GetLaunchSpeed(m_SpringboardData.bounceHeight), GetLaunchSpeed(m_SpringboardData.superBounceHeight));
}

float superMarioBros::Springboard::GetLaunchSpeed(const float height)
{
    return std::sqrt(2.0f * GameData::GetInstance().GetWorldData().gravity.y * height);
}
