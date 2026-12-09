#include "CastleEnding.h"

#include "Engine/Components/Render.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/SceneManager.h"
#include "BridgePiece.h"
#include "../../Enemies/Bowser.h"
#include "../../Player/CameraClamping.h"
#include "../../Player/PlayerCharacter.h"
#include "../../../Core/GameState.h"
#include "../../../Singletons/GameManager.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cmath>
#include <memory>

void superMarioBros::CastleEnding::Trigger(PlayerCharacter* playerCharacter)
{
    if (m_IsTriggered) return;

    m_IsTriggered = true;
    m_PlayerCharacterCompPtr = playerCharacter;
    m_PlayerCharacterCompPtr->FreezeForCastleEnding();

    if (auto* spriteRender = GetOwner()->GetComponent<diji::SpriteRenderComponent>())
        spriteRender->DisableRender();

    if (const diji::GameObject* bowser = diji::SceneManager::GetInstance().GetGameObject("bowser"))
    {
        if (auto* bowserComp = bowser->GetComponent<Bowser>())
            bowserComp->FreezeForAxe();
    }

    if (m_IsBowserDefeated)
    {
        WalkToToad();
        return;
    }

    CollectBridgePieces();
    m_CollapseTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]
    {
        CollapseNextBridgePiece();
    }, m_CastleEndingData.collapseInterval, true);
}

void superMarioBros::CastleEnding::CollectBridgePieces()
{
    const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject();
    if (world == nullptr)
        return;

    for (const diji::Transform* childTransform : world->GetRootComponent()->GetChildren())
    {
        const diji::GameObject* child = childTransform->GetGameObject();
        if (child->GetComponent<BridgePiece>() != nullptr)
            m_BridgePieces.push_back(child);
    }

    const float axeX = GetOwner()->GetRootComponent()->GetWorldPosition().x;
    std::ranges::sort(m_BridgePieces, [axeX](const diji::GameObject* a, const diji::GameObject* b)
    {
        return std::abs(a->GetRootComponent()->GetWorldPosition().x - axeX) < std::abs(b->GetRootComponent()->GetWorldPosition().x - axeX);
    });
}

void superMarioBros::CastleEnding::CollapseNextBridgePiece()
{
    if (m_NextBridgePieceIndex >= m_BridgePieces.size())
    {
        diji::TimerManager::GetInstance().ClearTimer(m_CollapseTimerHandle);
        diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_CastleEndingData.bowserFallSound, false);
        (void)diji::TimerManager::GetInstance().SetTimer(this, [this]
        {
            WalkToToad();
        }, m_CastleEndingData.collapseEndDelay, false);
        return;
    }

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_CastleEndingData.collapseSound, false);
    m_BridgePieces[m_NextBridgePieceIndex]->Destroy();
    ++m_NextBridgePieceIndex;
}

void superMarioBros::CastleEnding::WalkToToad()
{
    GameManager::ApplyLevelCameraBounds(GameManager::GetInstance().GetCols());
    if (auto* cameraClamping = m_PlayerCharacterCompPtr->GetOwner()->GetComponent<CameraClamping>())
        cameraClamping->PanToPlayer(m_CastleEndingData.cameraPanSpeed);

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(m_CastleEndingData.worldClearSound, false);

    const diji::SceneManager& sceneManager = diji::SceneManager::GetInstance();
    const diji::GameObject* princess = sceneManager.GetGameObject("D_princess");
    m_IsPrincessEnding = princess != nullptr;
    const diji::GameObject* toad = m_IsPrincessEnding ? princess : sceneManager.GetGameObject("D_toad");
    if (toad == nullptr)
    {
        m_ToadPosition = GetOwner()->GetRootComponent()->GetWorldPosition();
        ShowEndText();
        return;
    }

    m_ToadPosition = toad->GetRootComponent()->GetWorldPosition();
    m_PlayerCharacterCompPtr->WalkTo(m_ToadPosition.x - m_CastleEndingData.toadStopDistance, [this]
    {
        ShowEndText();
    });
}

void superMarioBros::CastleEnding::ShowEndText() const
{
    SpawnEndText(m_CastleEndingData.firstLine, m_CastleEndingData.firstLineOffset);

    (void)diji::TimerManager::GetInstance().SetTimer(this, [this]
    {
        SpawnEndText(m_IsPrincessEnding ? m_CastleEndingData.princessSecondLine : m_CastleEndingData.secondLine, m_CastleEndingData.secondLineOffset);
    }, m_CastleEndingData.secondLineDelay, false);

    (void)diji::TimerManager::GetInstance().SetTimer(this, []
    {
        FinishLevel();
    }, m_CastleEndingData.secondLineDelay + m_CastleEndingData.finishDelay, false);
}

void superMarioBros::CastleEnding::SpawnEndText(const std::string& text, const sf::Vector2f& offset) const
{
    const sf::Vector2f position = m_ToadPosition + offset;

    auto endText = std::make_unique<diji::GameObject>();
    endText->SetObjectPosition(position);
    endText->AddComponent<diji::TextComp>(text, "fonts/PressStart2P-vaV7.ttf", sf::Color::White);
    endText->GetComponent<diji::TextComp>()->GetText().setCharacterSize(static_cast<unsigned int>(m_CastleEndingData.textSize));
    endText->AddComponent<diji::Render>();

    const diji::GameObject* endTextObject = diji::SceneManager::GetInstance().SpawnGameObject("ZZ_castleEndText", std::move(endText), position);
    if (const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject())
        endTextObject->AttachToObject(world, true);
}

void superMarioBros::CastleEnding::FinishLevel()
{
    const bool isInEditor = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::LevelEditor;
    if (isInEditor)
    {
        LevelEditorManager::GetInstance().StopPlayTest();
        return;
    }

    GameManager::GetInstance().SetLevelCleared();
}
