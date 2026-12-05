#pragma once
#include "Engine/Components/Component.h"
#include "../../Singletons/GameData.h"

namespace diji
{
    class Collider;
    class SpriteRenderComponent;
    class Transform;
}

namespace superMarioBros
{
    class PlayerCharacter;
    class WaterCurrent;

    class PlayerSwimming final : public diji::Component
    {
    public:
        explicit PlayerSwimming(diji::GameObject* ownerPtr);
        ~PlayerSwimming() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        [[nodiscard]] bool IsSwimming() const { return m_IsSwimming; }
        [[nodiscard]] bool IsControlCutOff() const;
        void UpdateSwimmingMode();
        void Stroke();
        void ReleaseStroke() { m_IsStrokeHeld = false; }
        void HeadBump() const;
        void ApplySwimPhysics(bool isOnGround);
        [[nodiscard]] bool UpdateAnimation(bool isOnGround);

    private:
        static constexpr int ARM_POSITIONS = 3;

        const PlayerData& m_PlayerData = GameData::GetInstance().GetPlayerData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        diji::Collider* m_ColliderCompPtr = nullptr;
        diji::SpriteRenderComponent* m_SpriteRenderCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;

        float m_StrokeTimer = 0.0f;
        float m_ArmTimer = 0.0f;
        float m_KickTimer = 0.0f;
        int m_ArmIndex = 0;
        bool m_IsKickFrame = false;
        bool m_IsSwimming = false;
        bool m_IsStrokeHeld = false;
        bool m_HasPendingStroke = false;

        void EnterSwimState() const;
        void ApplyCurrentPull(const WaterCurrent* current, float deltaTime) const;
        void UpdateArms(float deltaTime);
        void UpdateKick(float deltaTime);
    };
}
