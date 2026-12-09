#include "CustomCommands.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/PauseSingleton.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/SceneManager.h"
#include "../Components/Other/HUD/MainMenuSelection.h"
#include "../Components/Other/HUD/PauseMenu.h"
#include "../Components/Other/LevelObjects/BonusArea.h"
#include "../Components/Player/PlayerInputManager.h"
#include "../Core/GameState.h"
#include "../Singletons/GameData.h"

superMarioBros::MoveCharacter::MoveCharacter(diji::GameObject* actor, const sf::Vector2f& direction, const bool isMoving)
    : GameActorCommands { actor }
    , m_Direction { direction }
    , m_IsMoving { isMoving }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::MoveCharacter::Execute()
{
    if (m_IsMoving && diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    if (m_IsMoving)
        m_CharacterInput->Move(m_Direction);
    else
        m_CharacterInput->StopMove();
}

superMarioBros::ClimbVine::ClimbVine(diji::GameObject* actor, const float direction, const bool isStart)
    : GameActorCommands { actor }
    , m_Direction { direction }
    , m_IsStart { isStart }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::ClimbVine::Execute()
{
    if (m_IsStart && diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    m_CharacterInput->SetClimbInput(m_Direction, m_IsStart);
}

superMarioBros::CharacterJump::CharacterJump(diji::GameObject* actor, const bool isJumping)
    : GameActorCommands { actor }
    , m_IsJumping { isJumping }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::CharacterJump::Execute()
{
    if (m_IsJumping && diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    if (m_IsJumping)
        m_CharacterInput->Jump();
    else
        m_CharacterInput->ReleaseJump();
}

superMarioBros::TempAddImpulse::TempAddImpulse(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_Collider = actor->GetComponent<diji::Collider>();
}

void superMarioBros::TempAddImpulse::Execute()
{
    const float randomImpulse = GameData::GetInstance().GetPlayerData().debugRandomImpulse;
    m_Collider->ApplyImpulse({ diji::RandNumber::GetRandomRangeFloat(-randomImpulse, randomImpulse), diji::RandNumber::GetRandomRangeFloat(-randomImpulse, randomImpulse) });
}

superMarioBros::Sprint::Sprint(diji::GameObject* actor, const bool isSprinting)
    : GameActorCommands { actor }
    , m_IsSprinting { isSprinting }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::Sprint::Execute()
{
    if (m_IsSprinting && diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    m_IsSprinting ? m_CharacterInput->Sprint() : m_CharacterInput->StopSprint();
}

superMarioBros::Attack::Attack(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::Attack::Execute()
{
    if (diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    m_CharacterInput->Attack();
}

superMarioBros::MoveMainMenuSelection::MoveMainMenuSelection(diji::GameObject* actor, const int direction)
    : GameActorCommands { actor }
    , m_Direction { direction }
{
    m_MainMenuSelection = actor->GetComponent<MainMenuSelection>();
}

void superMarioBros::MoveMainMenuSelection::Execute()
{
    m_MainMenuSelection->MoveSelection(m_Direction);
}

superMarioBros::ConfirmMainMenuSelection::ConfirmMainMenuSelection(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_MainMenuSelection = actor->GetComponent<MainMenuSelection>();
}

void superMarioBros::ConfirmMainMenuSelection::Execute()
{
    m_MainMenuSelection->ConfirmSelection();
}

void superMarioBros::StartGame::Execute()
{
    diji::SceneManager::GetInstance().SetNextSceneToActivate(static_cast<int>(superMarioBrosState::LivesDisplayMenu));
}

superMarioBros::Pause::Pause(diji::GameObject* actor, const bool isConfirmKey)
    : GameActorCommands { actor }
    , m_IsConfirmKey { isConfirmKey }
{
    m_PauseMenu = actor->GetComponent<PauseMenu>();
}

void superMarioBros::Pause::Execute()
{
    if (diji::PauseSingleton::GetInstance().GetIsPaused() == false)
        m_PauseMenu->Open();
    else if (m_IsConfirmKey)
        m_PauseMenu->ConfirmSelection();
    else
        m_PauseMenu->Continue();
}

superMarioBros::PauseConfirmButton::PauseConfirmButton(diji::GameObject* actor, const bool isPressed)
    : GameActorCommands { actor }
    , m_IsPressed { isPressed }
{
    m_PauseMenu = actor->GetComponent<PauseMenu>();
}

void superMarioBros::PauseConfirmButton::Execute()
{
    if (m_IsPressed)
        m_PauseMenu->PressConfirmButton();
    else
        m_PauseMenu->ReleaseConfirmButton();
}

superMarioBros::MovePauseSelection::MovePauseSelection(diji::GameObject* actor, const int direction)
    : GameActorCommands { actor }
    , m_Direction { direction }
{
    m_PauseMenu = actor->GetComponent<PauseMenu>();
}

void superMarioBros::MovePauseSelection::Execute()
{
    m_PauseMenu->MoveSelection(m_Direction);
}

superMarioBros::Crouch::Crouch(diji::GameObject* actor, const bool isStart)
    : GameActorCommands { actor }
    , m_IsStart { isStart }
{
    m_CharacterInput = actor->GetComponent<PlayerInputManager>();
}

void superMarioBros::Crouch::Execute()
{
    if (m_IsStart && diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    m_CharacterInput->Crouch(m_IsStart);
}

superMarioBros::TriggerBonusArea::TriggerBonusArea(diji::GameObject* actor)
    : GameActorCommands { actor }
{
    m_BonusAreaPtr = actor->GetComponent<BonusArea>();
}

void superMarioBros::TriggerBonusArea::Execute()
{
    if (diji::PauseSingleton::GetInstance().GetIsPaused())
        return;

    m_BonusAreaPtr->TryTriggerBonusArea();
}
