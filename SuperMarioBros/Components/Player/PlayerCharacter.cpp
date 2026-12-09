#include "PlayerCharacter.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/Engine.h"
#include "Engine/Interfaces/IInterface.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/GameStateManager.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/RandNumber.h"
#include "Engine/Singleton/ResourceManager.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimerManager.h"
#include "PlayerInformation.h"
#include "PlayerInputManager.h"
#include "../Enemies/BaseEnemy.h"
#include "../Enemies/KoopaTroopa.h"
#include "../Other/HUD/PointsBehaviour.h"
#include "../Other/LevelObjects/CastleEnding.h"
#include "../Other/LevelObjects/CastleFlag.h"
#include "../Other/LevelObjects/Flag.h"
#include "../Other/LevelObjects/Springboard.h"
#include "../Other/LevelObjects/Vine.h"
#include "../../Core/GameState.h"
#include "../../Helpers/MarioHelpers.h"
#include "../../Interfaces/IKillable.h"
#include "../../Interfaces/IShoveable.h"
#include "../../Singletons/GameManager.h"
#include "../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cmath>
// #include <SFML/Window/Keyboard.hpp>

void superMarioBros::PlayerCharacter::Init()
{
    m_CurrentStateUPtr = std::make_unique<IdleState>();
    m_CurrentStateUPtr->OnEnter(GetOwner());

    m_TransformCompPtr = GetOwner()->GetRootComponent();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
    m_SpriteRenderCompPtr = GetOwner()->GetComponent<diji::SpriteRenderComponent>();

    if (const auto camera = diji::SceneManager::GetInstance().GetMainCamera())
        camera->GetComponent<diji::Camera>()->SetFollow(GetOwner());
    // todo introduce error logging system  like  unity debug.logerror

    SetRenderLayer(GameData::GetInstance().GetWorldData().playerRenderLayer);
}

void superMarioBros::PlayerCharacter::Start()
{
    LinkLevelObjects();
    LoadPosition();

    sf::Shader& starShader = diji::ResourceManager::GetInstance().LoadShader("", "shaders/star.frag");
    m_SpriteRenderCompPtr->SetShader(&starShader);

    CheckForSavedState();

    GameManager::GetInstance().OnBonusAreaTriggeredEvent.AddListener(this, &PlayerCharacter::PlayPipeTransitionAnimation);
}

void superMarioBros::PlayerCharacter::Update()
{
    // temp
    // const bool hasWindowFocus = window::g_window_ptr->hasFocus();
    // if (hasWindowFocus && sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::T))
    //     m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ 9000, 200 });
    //
    // if (hasWindowFocus && sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::R))
    // {
    //     GameManager::GetInstance().AddLife();
    //     PlayDeathSequence();
    // }
    //
    // const bool isGodModeKeyDown = hasWindowFocus && sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::G);
    // if (isGodModeKeyDown && m_WasGodModeKeyDown == false)
    //     m_IsDebugGodMode = !m_IsDebugGodMode;
    // m_WasGodModeKeyDown = isGodModeKeyDown;
    
    if (m_IsDead || m_IsPaused) return;

    if (m_IsInvincible)
    {
        InvisibilityFlash();
        CheckEnemyStomp();
    }
    
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    float killPlaneY = worldData.killPlaneY;
    if (GameManager::GetInstance().IsInVineArea())
        killPlaneY = worldData.vineAreaKillPlaneY;
    else if (GameManager::GetInstance().IsInWater())
        killPlaneY = worldData.waterKillPlaneY;

    if (m_TransformCompPtr->GetWorldPosition().y > killPlaneY && GameManager::GetInstance().IsInDropZone())
    {
        ReturnFromDropZone();
        return;
    }

    if (m_TransformCompPtr->GetWorldPosition().y > killPlaneY)
    {
        OnFallingInHoleEvent.Broadcast();
        HandleDeathSequence();
    }
}

void superMarioBros::PlayerCharacter::FixedUpdate()
{
    m_HasStompedThisStep = false;
    ApplySpringLaunchSpeedCap();
}

void superMarioBros::PlayerCharacter::LateUpdate()
{
    ApplySpringLaunchSpeedCap();

    if (m_IsDead || m_IsPaused) return;
    if (m_IsStartPoweredUp == false) return;
    
    UpdateStarPowerShader();
}

void superMarioBros::PlayerCharacter::OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo&)
{
    if (m_IsDead || m_IsPaused) return;
    const std::string& otherTag = other->GetTag();

    if (otherTag == "flagPole")
        HandleLevelCompletion(other->GetPosition());

    if (otherTag == "axe")
    {
        if (auto* castleEnding = other->GetParent()->GetComponent<CastleEnding>())
            castleEnding->Trigger(this);
        return;
    }

    if (m_IsDebugGodMode) return;

    if (otherTag == "bowser" || otherTag == "podoboo")
    {
        HitByHazard();
        return;
    }

    if (otherTag != "enemy" && otherTag != "koopa" && otherTag != "plant" && otherTag != "spiny") return;
    if (m_IsStartPoweredUp)
    {
        const auto enemyInterface = diji::InterfaceRegistry::GetInterface<IKillable>(other->GetParent());
        enemyInterface->Kill(m_TransformCompPtr->GetWorldPosition().x > other->GetPosition().x);
        return;
    }

    if (m_IsInvincible) return;
    if (otherTag == "plant" || otherTag == "spiny")
    {
        HitByEnemy();
        return;
    }

    const bool isKoopa = otherTag == "koopa";
    if (isKoopa && other->GetParent()->GetComponent<KoopaTroopa>()->IsStomped())
    {
        const auto enemyInterface = diji::InterfaceRegistry::GetInterface<IShoveable>(other->GetParent());
        enemyInterface->Shove(m_TransformCompPtr->GetWorldPosition().x > other->GetPosition().x);
        
        const std::string& pointsString = MarioHelpers::GetStompPointsAsString(m_BounceScoreMultiplier + 3);
        OnEnemyStompedEvent.Broadcast(other, pointsString);
        return;
    }
    
    if (IsValidStomp(other))
    {
        diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_stomp.wav", false);

        if (isKoopa)
            StompKoopa(other);
        else
            StompEnemy(other);
    }
    else
    {
        HitByEnemy();
    }
}

bool superMarioBros::PlayerCharacter::IsValidStomp(const diji::Collider* other) const
{
    if (GameManager::GetInstance().IsInWater())
        return false;

    const bool isAbove = m_TransformCompPtr->GetWorldPosition().y <= other->GetPosition().y;

    bool isValid = m_ColliderCompPtr->GetVelocity().y > 0.0f || m_HasStompedThisStep;
    if (isValid == false)
        isValid = other->GetVelocity().y < 0.0f;

    return isAbove && isValid;
}

void superMarioBros::PlayerCharacter::OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo)
{
    const std::string& otherTag = other->GetTag();

    if (otherTag == "springboard" && hitInfo.normal.y <= -0.5f && m_IsDead == false && m_IsPaused == false)
    {
        if (auto* springboard = other->GetParent()->GetComponent<Springboard>())
            springboard->TryStartBounce(GetOwner());
        return;
    }

    if (GROUND_TAGS.contains(otherTag) == false || hitInfo.normal.y > -0.5f)
        return;
    
    m_BounceScoreMultiplier = 0;
}

void superMarioBros::PlayerCharacter::SetTransitionState()
{
    m_PowerUpState = static_cast<PowerUpState>(GameManager::GetInstance().GetLastPlayerState());
    std::unique_ptr<PlayerStates> newState;
    if (m_PowerUpState == PowerUpState::Small)
        newState = std::make_unique<RunningState>();
    else if (m_PowerUpState == PowerUpState::Fire)
        newState = std::make_unique<FireRunningState>();
    else
        newState = std::make_unique<BigRunningState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());
}

void superMarioBros::PlayerCharacter::OnPowerUpCollected(const PowerUpType power)
{
    switch (power)
    {
    case PowerUpType::Mushroom:
    case PowerUpType::FireFlower:
        HandlePowerUpCollision();
        break;
    case PowerUpType::OneUpMushroom:
        GameManager::GetInstance().AddLife();
        break;
    case PowerUpType::Star:
        HandleStarPickup();
        break;
    case PowerUpType::None:
    default:  // NOLINT(clang-diagnostic-covered-switch-default)
        break;
    }
}

void superMarioBros::PlayerCharacter::HandleDeathSequence()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_mariodie.wav", false);
    diji::ServiceLocator::GetSoundSystem().StopMusic();

    m_IsDead = true;

    auto newState = std::make_unique<DeathState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0, 0 });
    m_ColliderCompPtr->SetAffectedByGravity(false);

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        PlayDeathSequence();
    }, 0.25f, false);
}

void superMarioBros::PlayerCharacter::PlayDeathSequence() const
{
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);

    m_ColliderCompPtr->ApplyImpulse(sf::Vector2f{ 0, -m_PlayerData.deathBumpStrength });

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        GameManager::GetInstance().LoseLife();
        GameManager::GetInstance().ResetLevel();
        
    }, 3.41f, false);
}

void superMarioBros::PlayerCharacter::LinkLevelObjects()
{
    for(const auto enemyCollider : GameManager::GetInstance().GetEnemyColliders())
        m_ColliderCompPtr->OverlapCollider(enemyCollider);

    if (const auto flag = diji::SceneManager::GetInstance().GetGameObject("E_flag"))
        flag->GetComponent<Flag>()->OnFlagAnimationFinishedEvent.AddListener(this, &PlayerCharacter::StopFlagAnimAndMoveToCastle);
}

void superMarioBros::PlayerCharacter::SetCrouchHitbox(const bool isCrouched)
{
    m_HasCrouchHitbox = isCrouched;

    if (isCrouched)
    {
        m_ColliderCompPtr->ResizeCollider(sf::Vector2f{ m_PlayerData.width, m_PlayerData.height });
        m_ColliderCompPtr->SetColliderOffset(sf::Vector2f{ 0.0f, m_PlayerData.height * 0.5f });
    }
    else
    {
        ApplyBigCollider();
    }
}

void superMarioBros::PlayerCharacter::ApplyBigCollider() const
{
    m_ColliderCompPtr->ResizeCollider(sf::Vector2f{ m_PlayerData.width, m_PlayerData.bigHeight });
    m_ColliderCompPtr->SetColliderOffset(sf::Vector2f{ 0.0f, m_PlayerData.height - m_PlayerData.bigHeight * 0.5f });
}

void superMarioBros::PlayerCharacter::LoadPosition() const
{
    const bool isInLevel = static_cast<superMarioBrosState>(diji::GameStateManager::GetInstance().GetCurrentGameState()) == superMarioBrosState::Level;
    if (isInLevel == false && LevelEditorManager::GetInstance().IsPlayTesting() == false) return;
    
    const auto& gameManager = GameManager::GetInstance();
    if (gameManager.IsCheckPointActivated())
        m_TransformCompPtr->SetWorldPosition(gameManager.GetCheckPointPosition());
    else
        m_TransformCompPtr->SetWorldPosition(static_cast<sf::Vector2f>(gameManager.GetStartPosition()));
}

void superMarioBros::PlayerCharacter::PlayGrowthAnimation()
{
    m_IsPaused = true;
    
    // play animation
    std::unique_ptr<PlayerStates> newState = std::make_unique<GrowthAnimationState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());

    ApplyBigCollider();
    m_TransformCompPtr->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + sf::Vector2f{ 0.0f, -m_PlayerData.height * 0.5f });

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        std::unique_ptr<PlayerStates> newBigState = std::make_unique<BigIdleState>();
        m_CurrentStateUPtr = std::move(newBigState);
        m_CurrentStateUPtr->OnEnter(GetOwner());
    
        m_IsPaused = false;
        OnPoweringUpEvent.Broadcast(false);
        m_ColliderCompPtr->SetAffectedByGravity(true);
    }, 0.78f, false);
}

void superMarioBros::PlayerCharacter::PlayShrinkAnimation()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_pipe.wav", false);

    m_IsPaused = true;
    OnPoweringUpEvent.Broadcast(true);
    GameManager::GetInstance().SwitchCurrentPlayerState();

    // play animation
    std::unique_ptr<PlayerStates> newState = std::make_unique<ShrinkAnimationState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());
    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    
    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_SpriteRenderCompPtr->SetStartingFrameX(2);
        m_SpriteRenderCompPtr->SetTotalAnimationFrames(8);
        m_SpriteRenderCompPtr->SetCurrentAnimationFrame(0);
        m_SpriteRenderCompPtr->UpdateFrame();
    }, 0.32f, false);

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        m_ColliderCompPtr->SetAffectedByGravity(true);
        m_HasCrouchHitbox = false;
        m_ColliderCompPtr->SetColliderOffset(sf::Vector2f{ 0.0f, 0.0f });
        m_ColliderCompPtr->ResizeCollider(sf::Vector2f{ m_PlayerData.width, m_PlayerData.height });

        std::unique_ptr<PlayerStates> newBigState = std::make_unique<IdleState>();
        m_CurrentStateUPtr = std::move(newBigState);
        m_CurrentStateUPtr->OnEnter(GetOwner());

        m_IsInvincible = true;
        m_InvincibilityTimer = 2.2f;
        m_IsPaused = false;
        OnPoweringUpEvent.Broadcast(false);
    }, 1.12f, false);
}

void superMarioBros::PlayerCharacter::HandlePowerUpCollision()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_powerup.wav", false);

    bool skip = false;
    m_ColliderCompPtr->SetAffectedByGravity(false);
    if (m_PowerUpState == PowerUpState::Small)
    {
        m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
        GameManager::GetInstance().SwitchCurrentPlayerState();
        m_PowerUpState = PowerUpState::Big;
        PlayGrowthAnimation();
    }
    else if (m_PowerUpState == PowerUpState::Big)
    {
        m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
        m_PowerUpState = PowerUpState::Fire;
        PlayFireTransitionAnimation();
    }
    else
    {
        skip = true;
        m_ColliderCompPtr->SetAffectedByGravity(true);
    }

    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(1000);
    if (skip) return;
    OnPoweringUpEvent.Broadcast(true);
}

void superMarioBros::PlayerCharacter::InvisibilityFlash()
{
    m_InvincibilityTimer -= m_TimeSingletonInstance.GetDeltaTime();
    m_InvincibilityRenderTimer -= m_TimeSingletonInstance.GetDeltaTime();

    if (m_InvincibilityRenderTimer <= 0.0f)
    {
        m_InvincibilityRenderTimer += 0.05f;
        m_SpriteRenderCompPtr->ToggleRendering();
    }
    
    if (m_InvincibilityTimer <= 0.0f)
    {
        m_InvincibilityRenderTimer = 0.0f;
        m_SpriteRenderCompPtr->EnableRender();
        m_IsInvincible = false;
    }
}

void superMarioBros::PlayerCharacter::CheckEnemyStomp()
{
    const sf::FloatRect aabb = m_ColliderCompPtr->GetAABB();
    constexpr sf::Vector2f dir = { 0, 1 };
    const float rayY = aabb.position.y + aabb.size.y - m_PlayerData.stompRayInset;
    const sf::Vector2f TopLeft = { aabb.position.x + m_PlayerData.rayEdgeInset, rayY };
    const sf::Vector2f TopRight = { aabb.position.x + aabb.size.x - m_PlayerData.rayEdgeInset, rayY };
    
    auto ValidateEnemyStomp = [&](const diji::Collider* other) -> void
    {
        if (IsValidStomp(other) == false) return;

        if (other->GetTag() == "koopa")
            StompKoopa(other);
        else
            StompEnemy(other);
    };
    
    if (const auto hit =  diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(TopLeft, dir, 10.0f, m_ColliderCompPtr))
    {
        if (hit->info.hasCollision && hit->collider->GetTag() == "enemy")
            ValidateEnemyStomp(hit->collider);
    }

    if (const auto hit =  diji::SceneManager::GetInstance().GetPhysicsWorld()->Raycast(TopRight, dir, 10.0f, m_ColliderCompPtr))
    {
        if (hit->info.hasCollision && hit->collider->GetTag() == "enemy")
            ValidateEnemyStomp(hit->collider);
    }
}

void superMarioBros::PlayerCharacter::StompEnemy(const diji::Collider* other)
{
    // I'm capping vertical velocity so max it out to ensure the bounce is same height as normal jump
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, 0.0f });
    m_ColliderCompPtr->ApplyImpulse(sf::Vector2f(0, -m_PlayerData.deathBumpStrength));

    const BaseEnemy* enemy = other->GetOwner()->GetComponent<BaseEnemy>();
    if (const int fixedPoints = enemy != nullptr ? enemy->GetStompPoints() : 0; fixedPoints > 0)
    {
        GameManager::GetInstance().OnScoreAddedEvent.Broadcast(fixedPoints);
        OnEnemyStompedEvent.Broadcast(other, std::to_string(fixedPoints));
        m_ColliderCompPtr->IgnoreCollider(other);
        return;
    }

    if (m_HasStompedThisStep)
        ++m_BounceScoreMultiplier;

    ++m_BounceScoreMultiplier;
    m_HasStompedThisStep = true;
    const std::string& pointsString = MarioHelpers::GetStompPointsAsString(m_BounceScoreMultiplier);
    OnEnemyStompedEvent.Broadcast(other, pointsString);

    m_ColliderCompPtr->IgnoreCollider(other);
}

void superMarioBros::PlayerCharacter::StompKoopa(const diji::Collider* other)
{
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_ColliderCompPtr->GetVelocity().x, 0.0f });
    m_ColliderCompPtr->ApplyImpulse(sf::Vector2f(0, -m_PlayerData.deathBumpStrength));

    if (m_HasStompedThisStep)
        ++m_BounceScoreMultiplier;

    ++m_BounceScoreMultiplier;
    m_HasStompedThisStep = true;
    const std::string& pointsString = MarioHelpers::GetStompPointsAsString(m_BounceScoreMultiplier);
    OnEnemyStompedEvent.Broadcast(other, pointsString);
}

void superMarioBros::PlayerCharacter::PlayFireTransitionAnimation()
{
    m_IsPaused = true;
    
    // play animation
    std::unique_ptr<PlayerStates> newState = std::make_unique<FireAnimationState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());

    (void)diji::TimerManager::GetInstance().SetTimer(this, [&]()
    {
        std::unique_ptr<PlayerStates> newBigState = std::make_unique<FireIdleState>();
        m_CurrentStateUPtr = std::move(newBigState);
        m_CurrentStateUPtr->OnEnter(GetOwner());
    
        m_IsPaused = false;
        OnPoweringUpEvent.Broadcast(false);
        m_ColliderCompPtr->SetAffectedByGravity(true);
    }, 0.78f, false);
}

void superMarioBros::PlayerCharacter::PlayPipeTransitionAnimation(const diji::Directions pipeEntranceDirection)
{
    const sf::Vector2f direction = diji::Helpers::DirectionToVector<float>(pipeEntranceDirection);

    m_IsPaused = true;
    OnPipeTransitionEvent.Broadcast(true);
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_pipe.wav", false);

    m_PreviousCollisionResponse = m_ColliderCompPtr->GetCollisionResponse();
    m_ColliderCompPtr->SetCollisionResponse(diji::Collider::CollisionResponse::Ignore);
    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });

    const float playerSize = direction.y != 0.0f ? GetPlayerHeight() : m_PlayerData.height;

    MoveThroughPipe(direction, playerSize * m_PlayerData.pipeTravelDistanceMultiplier, playerSize, false, [this]()
    {
        if (GameManager::GetInstance().HasPendingLevelWarp())
        {
            GameManager::GetInstance().WarpToLevel();
            return;
        }

        GameManager::GetInstance().HideCurrentArea();

        (void)diji::TimerManager::GetInstance().SetTimer(this, [this]()
        {
            auto& gameManager = GameManager::GetInstance();
            const auto [position, exitType, isClimbingVine] = gameManager.ShowNextArea();
            OnPipeExitStartedEvent.Broadcast();

            if (isClimbingVine)
            {
                StartVineArrival(position);
                return;
            }

            if (exitType == WarpExitType::Drop)
            {
                TeleportPlayer(position);
                EndPipeTransition();
                return;
            }

            const float height = GetPlayerHeight();
            const float distance = height * m_PlayerData.pipeTravelDistanceMultiplier;
            TeleportPlayer(sf::Vector2f{ position.x, position.y - height * 0.5f + distance });
            diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_pipe.wav", false);

            MoveThroughPipe(diji::Transform::UP, distance, height, true, [this]()
            {
                EndPipeTransition();
            });
        }, m_PlayerData.pipeBlackScreenDuration, false);
    });
}

void superMarioBros::PlayerCharacter::MoveThroughPipe(const sf::Vector2f& direction, const float distance, const float playerSize, const bool isExitingPipe, const std::function<void()>& onFinished)
{
    const sf::Vector2f originalPos = m_TransformCompPtr->GetWorldPosition();
    UpdatePipeVisibility(isExitingPipe ? distance : 0.0f, playerSize);

    m_PipeTimelinePtr = diji::SceneManager::GetInstance().CreateTimeline(GetOwner());
    auto& track = m_PipeTimelinePtr->AddFloatTrack("MoveThroughPipe");

    track.keys =
    {
        { .time = 0.0f,                     .value = 0.0f },
        { .time = m_PlayerData.pipeTransitionDuration, .value = distance }
    };

    track.onValue = [this, originalPos, direction, distance, playerSize, isExitingPipe](const float currentDistance)
    {
        m_TransformCompPtr->SetWorldPosition(
        {
            originalPos.x + direction.x * currentDistance,
            originalPos.y + direction.y * currentDistance
        });

        UpdatePipeVisibility(isExitingPipe ? distance - currentDistance : currentDistance, playerSize);
    };

    auto& [eventName, eventKeysVec] = m_PipeTimelinePtr->GetEventTrack("OnAnimationEnd");
    eventKeysVec =
    {
        { .time= m_PlayerData.pipeTransitionDuration, .callback= onFinished }
    };
}

void superMarioBros::PlayerCharacter::EndPipeTransition()
{
    m_ColliderCompPtr->SetCollisionResponse(m_PreviousCollisionResponse);
    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    m_SpriteRenderCompPtr->EnableRender();

    m_IsPaused = false;
    OnPipeTransitionEvent.Broadcast(false);
}

void superMarioBros::PlayerCharacter::UpdatePipeVisibility(const float depthInPipe, const float playerSize) const
{
    if (depthInPipe < playerSize)
        m_SpriteRenderCompPtr->EnableRender();
    else
        m_SpriteRenderCompPtr->DisableRender();
}

void superMarioBros::PlayerCharacter::TeleportPlayer(const sf::Vector2f& position) const
{
    m_TransformCompPtr->SetWorldPosition(position);

    // syncing twice sets both the last and new collider positions, otherwise the collider interpolates from the old position for a frame
    m_ColliderCompPtr->SyncTransform();
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::PlayerCharacter::StartVineArrival(const sf::Vector2f& arrivalPosition)
{
    const VineData& vineData = GameData::GetInstance().GetVineData();
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;

    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float screenBottom = std::ceil((view.getCenter().y + view.getSize().y * 0.5f) / tileSize) * tileSize;
    const float vineX = arrivalPosition.x - tileSize * 0.5f;
    const float vineTop = std::floor((arrivalPosition.y - tileSize) / tileSize) * tileSize;

    const Vine* vine = Vine::SpawnVine(GameManager::GetInstance().GetBonusAreaWorldGameObject(), sf::Vector2f{ vineX, screenBottom }, std::string{}, screenBottom - vineTop);
    TeleportPlayer(sf::Vector2f{ vineX - vineData.climbOffsetX, screenBottom + GetPlayerHeight() * 0.5f });
    EndPipeTransition();

    GetOwner()->GetComponent<PlayerInputManager>()->StartVineArrival(vine, arrivalPosition.y);
}

void superMarioBros::PlayerCharacter::ReturnFromDropZone()
{
    auto& gameManager = GameManager::GetInstance();
    gameManager.HideCurrentArea();
    const AreaArrival returnArea = gameManager.ShowNextArea();
    OnPipeExitStartedEvent.Broadcast();

    const sf::View& view = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float screenTop = view.getCenter().y - view.getSize().y * 0.5f;
    TeleportPlayer(sf::Vector2f{ returnArea.position.x, screenTop - GetPlayerHeight() * 0.5f });
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
}

float superMarioBros::PlayerCharacter::GetPlayerHeight() const
{
    return m_PowerUpState == PowerUpState::Small ? m_PlayerData.height : m_PlayerData.height * 2.0f;
}

void superMarioBros::PlayerCharacter::HandleStarPickup()
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_powerup.wav", false);
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/InvincibilityLoop.ogg", true);

    m_IsStartPoweredUp = true;
    m_StarPowerTimer = 0;
    m_SpriteRenderCompPtr->SetRenderWithShader(true);
}

void superMarioBros::PlayerCharacter::UpdateStarPowerShader()
{
    m_StarPowerTimer += m_TimeSingletonInstance.GetDeltaTime();
    const auto starShader = m_SpriteRenderCompPtr->GetShader();
    
    starShader->setUniform("texture", sf::Shader::CurrentTexture);
    starShader->setUniform("time", m_StarPowerTimer);
    const int paletteIndex = static_cast<int>(m_StarPowerTimer * m_PlayerData.starFlashSpeed) % 4;
    starShader->setUniform("paletteIndex", paletteIndex);

    if (m_StarPowerTimer >= 11.0f)
    {
        m_IsStartPoweredUp = false;
        m_SpriteRenderCompPtr->SetRenderWithShader(false);
        GameManager::GetInstance().PlayAreaMusic();
    }
}

void superMarioBros::PlayerCharacter::HandleLevelCompletion(const sf::Vector2f& center)
{
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_flagpole.wav", false);
    FreezeForLevelEnd();

    m_FlagCenter = center;
    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ center.x - 20.0f, m_TransformCompPtr->GetWorldPosition().y });
    m_SpriteRenderCompPtr->SetSpriteLookingRight();
    std::unique_ptr<PlayerStates> newState;
    if (m_PowerUpState == PowerUpState::Small)
        newState = std::make_unique<FlagPoleSlideState>();
    else if (m_PowerUpState == PowerUpState::Fire)
        newState = std::make_unique<FireFlagPoleSlideState>();
    else
        newState = std::make_unique<BigFlagPoleSlideState>();
    
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());

    // create timeline for moving down the pole
    m_FlagPoleTimelinePtr = diji::SceneManager::GetInstance().CreateTimeline(GetOwner());
    sf::Vector2f originalPos = m_TransformCompPtr->GetWorldPosition();

    const float groundDistance = m_PowerUpState == PowerUpState::Small ? 476.0f : 452.0f;
    const float distanceToMove = groundDistance - originalPos.y;
    auto &track = m_FlagPoleTimelinePtr->AddFloatTrack("MoveVertically");
    track.keys = { { .time= 0.0f, .value= 0.0f }, { .time= distanceToMove * m_PlayerData.flagSlideTimePerUnit, .value= distanceToMove } };
    
    track.onValue = [&, originalPos](const float y)
    {
        m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ originalPos.x, originalPos.y + y });
    };

    // handle pole score
    const sf::FloatRect playerAABB = m_ColliderCompPtr->GetAABB();
    const float feetY = playerAABB.position.y + playerAABB.size.y;
    size_t index = 0;
    while (index < m_PlayerData.flagPointHeights.size() && feetY < m_PlayerData.flagPointHeights[index])
        ++index;

    const int flagPoints = m_PlayerData.flagPoints[index];

    GameManager::GetInstance().OnScoreAddedEvent.Broadcast(flagPoints);
    const std::string pointsString = std::to_string(flagPoints);
    auto pointsText = std::make_unique<diji::GameObject>();
    pointsText->SetObjectPosition(sf::Vector2f{ originalPos.x + 65.0f, 425.0f });
    pointsText->AddComponent<diji::TextComp>(pointsString, "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    pointsText->GetComponent<diji::TextComp>()->GetText().setCharacterSize(18);
    pointsText->AddComponent<diji::Render>();
    pointsText->AddComponent<PointsBehaviour>(true);
    pointsText->GetComponent<PointsBehaviour>()->SetSpeed(-375.0f);
    pointsText->GetComponent<PointsBehaviour>()->SetMaxHeight(-75.0f);

    const diji::GameObject* pointsTextObject = diji::SceneManager::GetInstance().SpawnGameObject("ZZ_pointsText", std::move(pointsText), sf::Vector2f{ originalPos.x + 65.0f, 425.0f });
    if (const diji::GameObject* flag = diji::SceneManager::GetInstance().GetGameObject("E_flag"))
    {
        if (const diji::Transform* worldTransform = flag->GetRootComponent()->GetParent())
            pointsTextObject->AttachToObject(worldTransform->GetGameObject(), true);
    }
}

void superMarioBros::PlayerCharacter::StopFlagAnimAndMoveToCastle()
{
    if (m_IsFlagTriggered) return;

    m_IsFlagTriggered = true;
    m_FlagPoleTimelinePtr->Stop();
    m_SpriteRenderCompPtr->SetSpriteLookingLeft();
    m_SpriteRenderCompPtr->Pause();
    TeleportPlayer(sf::Vector2f{ m_FlagCenter.x + 20.0f, m_TransformCompPtr->GetWorldPosition().y });
    diji::ServiceLocator::GetSoundSystem().AddSoundRequest("sound/smb_stage_clear.wav", false);

    (void)diji::TimerManager::GetInstance().SetTimer(this, [this]
    {
        const float startX = m_TransformCompPtr->GetWorldPosition().x;
        WalkTo(startX + SelectLevelEndCastle(startX), [this]
        {
            OnCastleReachedEvent.Broadcast();
            SetActive(false);
        });
    }, 0.4f, false);
}

float superMarioBros::PlayerCharacter::SelectLevelEndCastle(const float startX) const
{
    const diji::GameObject* world = GameManager::GetInstance().GetWorldGameObject();
    if (world == nullptr)
        return m_PlayerData.castleWalkDefaultDistance;

    CastleFlag* closestAhead = nullptr;
    CastleFlag* closestAny = nullptr;
    float closestAheadDistance = 0.0f;
    float closestAnyDistance = 0.0f;

    for (const diji::Transform* childTransform : world->GetRootComponent()->GetChildren())
    {
        const diji::GameObject* child = childTransform->GetGameObject();
        CastleFlag* castleFlag = child->GetComponent<CastleFlag>();
        if (castleFlag == nullptr)
            continue;

        const float offset = child->GetRootComponent()->GetWorldPosition().x - startX;
        if (closestAny == nullptr || std::abs(offset) < closestAnyDistance)
        {
            closestAny = castleFlag;
            closestAnyDistance = std::abs(offset);
        }

        if (offset >= 0.0f && (closestAhead == nullptr || offset < closestAheadDistance))
        {
            closestAhead = castleFlag;
            closestAheadDistance = offset;
        }
    }

    CastleFlag* levelEndCastle = closestAhead != nullptr ? closestAhead : closestAny;
    if (levelEndCastle == nullptr)
        return m_PlayerData.castleWalkDefaultDistance;

    levelEndCastle->SetIsLevelEndCastle(true);
    return std::max(closestAhead != nullptr ? closestAheadDistance : 0.0f, m_PlayerData.width);
}

void superMarioBros::PlayerCharacter::CheckForSavedState()
{
    m_PowerUpState = static_cast<PowerUpState>(GameManager::GetInstance().GetLastPlayerState());

    if (m_PowerUpState != PowerUpState::Small)
    {
        ApplyBigCollider();
        m_TransformCompPtr->SetWorldPosition(m_TransformCompPtr->GetWorldPosition() + sf::Vector2f{ 0.0f, -m_PlayerData.height * 0.5f });

        std::unique_ptr<PlayerStates> newState;
        if (m_PowerUpState == PowerUpState::Fire)
            newState = std::make_unique<FireIdleState>();
        else
            newState = std::make_unique<BigIdleState>();
        
        m_CurrentStateUPtr = std::move(newState);
        m_CurrentStateUPtr->OnEnter(GetOwner());
    }
}

void superMarioBros::PlayerCharacter::FreezeForCastleEnding()
{
    FreezeForLevelEnd();
    m_SpriteRenderCompPtr->Pause();
}

void superMarioBros::PlayerCharacter::FreezeForLevelEnd()
{
    diji::ServiceLocator::GetSoundSystem().StopMusic();

    m_IsPaused = true;
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
    m_ColliderCompPtr->SetAffectedByGravity(false);

    OnLevelFinishedEvent.Broadcast();
}

void superMarioBros::PlayerCharacter::WalkTo(const float targetX, const std::function<void()>& onArrived)
{
    m_SpriteRenderCompPtr->SetSpriteLookingRight();
    m_ColliderCompPtr->SetAffectedByGravity(true);

    const sf::Vector2f originalPos = m_TransformCompPtr->GetWorldPosition();
    const float walkDistance = std::max(targetX - originalPos.x, 0.0f);
    if (walkDistance <= 0.0f)
    {
        EnterIdleState();
        onArrived();
        return;
    }

    EnterWalkingState();
    const float walkDuration = walkDistance / m_PlayerData.castleWalkSpeed;

    diji::Timeline* walkTimeline = diji::SceneManager::GetInstance().CreateTimeline(GetOwner());
    auto& track = walkTimeline->AddFloatTrack("MoveHorizontally");
    track.keys = { { .time= 0.0f, .value= 0.0f }, { .time= walkDuration, .value= walkDistance } };
    track.onValue = [this, originalPos](const float x)
    {
        m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ originalPos.x + x, m_TransformCompPtr->GetWorldPosition().y });
    };

    auto& [eventName, eventKeysVec] = walkTimeline->AddEventTrack("OnWalkEnd");
    eventKeysVec =
    {
        { .time= walkDuration, .callback= [this, onArrived]()
            {
                EnterIdleState();
                onArrived();
            }
        }
    };
}

void superMarioBros::PlayerCharacter::EnterWalkingState()
{
    std::unique_ptr<PlayerStates> newState;
    if (m_PowerUpState == PowerUpState::Small)
        newState = std::make_unique<WalkingState>();
    else if (m_PowerUpState == PowerUpState::Fire)
        newState = std::make_unique<FireWalkingState>();
    else
        newState = std::make_unique<BigWalkingState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());
}

void superMarioBros::PlayerCharacter::EnterIdleState()
{
    std::unique_ptr<PlayerStates> newState;
    if (m_PowerUpState == PowerUpState::Small)
        newState = std::make_unique<IdleState>();
    else if (m_PowerUpState == PowerUpState::Fire)
        newState = std::make_unique<FireIdleState>();
    else
        newState = std::make_unique<BigIdleState>();
    m_CurrentStateUPtr = std::move(newState);
    m_CurrentStateUPtr->OnEnter(GetOwner());
}

void superMarioBros::PlayerCharacter::OnSpringLanded(const diji::Collider* springCollider)
{
    m_SpringColliderPtr = springCollider;
    m_SpringRestY = m_TransformCompPtr->GetWorldPosition().y;
    const SpringboardData& springboardData = GameData::GetInstance().GetSpringboardData();
    m_SpringStoredVelocityX = m_ColliderCompPtr->GetVelocity().x * springboardData.exitHorizontalSpeedScale;
    if (std::abs(m_SpringStoredVelocityX) < springboardData.exitMinHorizontalSpeed)
        m_SpringStoredVelocityX = 0.0f;
    m_IsSpringSuperJumpWindow = false;
    m_HasSpringSuperJump = false;

    m_ColliderCompPtr->IgnoreCollider(springCollider);
    m_ColliderCompPtr->SetAffectedByGravity(false);
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ 0.0f, 0.0f });
}

void superMarioBros::PlayerCharacter::OnSpringMoved(const float offsetY, const bool isSuperJumpWindow)
{
    m_IsSpringSuperJumpWindow = isSuperJumpWindow;
    m_TransformCompPtr->SetWorldPosition(sf::Vector2f{ m_TransformCompPtr->GetWorldPosition().x, m_SpringRestY + offsetY });
    m_ColliderCompPtr->SyncTransform();
}

void superMarioBros::PlayerCharacter::LaunchFromSpring(const float normalSpeed, const float superSpeed)
{
    m_ColliderCompPtr->StopIgnoringCollider(m_SpringColliderPtr);
    m_SpringColliderPtr = nullptr;
    m_IsSpringSuperJumpWindow = false;

    m_SpringLaunchSpeed = m_HasSpringSuperJump ? superSpeed : normalSpeed;
    m_HasSpringSuperJump = false;
    m_SpringNormalMaxSpeedY = m_ColliderCompPtr->GetMaxVelocity().y;

    m_ColliderCompPtr->SetAffectedByGravity(true);
    m_ColliderCompPtr->SetMaxVelocity(sf::Vector2f{ m_ColliderCompPtr->GetMaxVelocity().x, std::max(m_SpringNormalMaxSpeedY, m_SpringLaunchSpeed) });
    m_ColliderCompPtr->SetVelocity(sf::Vector2f{ m_SpringStoredVelocityX, -m_SpringLaunchSpeed });
}

void superMarioBros::PlayerCharacter::ApplySpringLaunchSpeedCap()
{
    if (m_SpringLaunchSpeed <= 0.0f) return;

    const sf::Vector2f maxVelocity = m_ColliderCompPtr->GetMaxVelocity();
    if (m_ColliderCompPtr->GetVelocity().y >= 0.0f)
    {
        m_SpringLaunchSpeed = 0.0f;
        m_ColliderCompPtr->SetMaxVelocity(sf::Vector2f{ maxVelocity.x, m_SpringNormalMaxSpeedY });
        return;
    }

    if (maxVelocity.y < m_SpringLaunchSpeed)
        m_ColliderCompPtr->SetMaxVelocity(sf::Vector2f{ maxVelocity.x, m_SpringLaunchSpeed });
}

void superMarioBros::PlayerCharacter::QueueSpringSuperJump()
{
    if (m_IsSpringSuperJumpWindow)
        m_HasSpringSuperJump = true;
}

void superMarioBros::PlayerCharacter::HitByHazard()
{
    if (m_IsDead || m_IsPaused || m_IsStartPoweredUp || m_IsInvincible || m_IsDebugGodMode) return;

    HitByEnemy();
}

void superMarioBros::PlayerCharacter::HitByEnemy()
{
    OnHitByEnemyEvent.Broadcast();
    if (m_PowerUpState == PowerUpState::Big || m_PowerUpState == PowerUpState::Fire)
    {
        m_PowerUpState = PowerUpState::Small;
        PlayShrinkAnimation();
    }
    else
    {
        HandleDeathSequence();
    }
}
