#include "BonusArea.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Input/InputManager.h"
#include "Engine/Singleton/TimeSingleton.h"
#include "../../Player/PlayerInputManager.h"
#include "../../../Input/CustomCommands.h"
#include "../../../Singletons/GameData.h"
#include "../../../Singletons/GameManager.h"

#include <cmath>

void superMarioBros::BonusArea::Start()
{
    switch (m_BonusAreaEntranceDirection)
    {
    case diji::Directions::Down:
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::PRESSED, sf::Keyboard::Scancode::S);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::PRESSED, sf::Keyboard::Scancode::Down);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::PLAYER1, diji::KeyState::PRESSED, diji::Controller::Button::DPadDown);
        break;
    case diji::Directions::Right:
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::HELD, sf::Keyboard::Scancode::D);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::HELD, sf::Keyboard::Scancode::Right);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::PLAYER1, diji::KeyState::HELD, diji::Controller::Button::DPadRight);
        break;
    case diji::Directions::Left:
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::HELD, sf::Keyboard::Scancode::A);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::HELD, sf::Keyboard::Scancode::Left);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::PLAYER1, diji::KeyState::HELD, diji::Controller::Button::DPadLeft);
        break;
    case diji::Directions::Up:
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::PRESSED, sf::Keyboard::Scancode::W);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::KEYBOARD, diji::KeyState::PRESSED, sf::Keyboard::Scancode::Up);
        BindCommand<TriggerBonusArea>(diji::PlayerIdx::PLAYER1, diji::KeyState::PRESSED, diji::Controller::Button::DPadUp);
        break;
    case diji::Directions::None:
        break;
    }
}

void superMarioBros::BonusArea::Update()
{
    if (m_EntryBufferTimer <= 0.0f || m_IsAlreadyTriggered)
        return;

    m_EntryBufferTimer -= diji::TimeSingleton::GetInstance().GetDeltaTime();
    (void)TryEnter();
}

void superMarioBros::BonusArea::OnTriggerEnter(const diji::Collider* collider, const diji::CollisionInfo&)
{
    m_PlayerIsOnTarget = collider->GetTag() == "player";

    if (m_PlayerIsOnTarget)
        m_PlayerColliderPtr = collider;
}

void superMarioBros::BonusArea::OnTriggerExit(const diji::Collider* collider, const diji::CollisionInfo& )
{
    if (collider->GetTag() == "player")
        m_PlayerIsOnTarget = false;
}

void superMarioBros::BonusArea::TryTriggerBonusArea()
{
    if (m_IsAlreadyTriggered || TryEnter())
        return;

    const bool isPressEntrance = m_BonusAreaEntranceDirection == diji::Directions::Down || m_BonusAreaEntranceDirection == diji::Directions::Up;
    if (isPressEntrance)
        m_EntryBufferTimer = GameData::GetInstance().GetPlayerData().pipeEntryBufferTime;
}

bool superMarioBros::BonusArea::TryEnter()
{
    if (m_PlayerIsOnTarget == false || IsPlayerAlignedWithPipe() == false)
        return false;

    GameManager::GetInstance().TriggerWarp(m_BonusAreaEntranceDirection, m_TargetMap, m_TargetLevel);
    m_IsAlreadyTriggered = true;
    m_EntryBufferTimer = 0.0f;
    return true;
}

bool superMarioBros::BonusArea::IsPlayerAlignedWithPipe() const
{
    const sf::Vector2f pipeCenter = GetOwner()->GetRootComponent()->GetWorldPosition();

    if (m_BonusAreaEntranceDirection == diji::Directions::Left || m_BonusAreaEntranceDirection == diji::Directions::Right)
    {
        const sf::FloatRect playerBounds = m_PlayerColliderPtr->GetAABB();
        const float playerBottom = playerBounds.position.y + playerBounds.size.y;

        return playerBottom > pipeCenter.y && m_PlayerColliderPtr->GetOwner()->GetComponent<PlayerInputManager>()->IsOnGround();
    }

    const float maxEntryOffset = GameData::GetInstance().GetWorldData().tileSize * 0.4f;

    return std::abs(m_PlayerColliderPtr->GetPosition().x - pipeCenter.x) <= maxEntryOffset;
}
