#pragma once
#include "BaseEnemy.h"

#include <memory>
#include <SFML/Graphics/Rect.hpp>

namespace superMarioBros
{
    class Lakitu final : public BaseEnemy
    {
    public:
        explicit Lakitu(diji::GameObject* ownerPtr) : BaseEnemy{ ownerPtr } {}
        ~Lakitu() noexcept override = default;

        void Start() override;
        void Update() override {}
        void FixedUpdate() override;

        void OnTriggerEnter(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleStomp(const diji::Collider* other, const std::string& score) override;
        void HandleBumpedBehavior(bool isBumpingLeft, const bool addPoints = true) override;
        void Kill(bool isBumpingLeft, const bool addPoints = true) override;
        [[nodiscard]] int GetStompPoints() const override { return m_LakituData.stompPoints; }

    private:
        enum class LakituState
        {
            Starting,
            Hovering,
            Fleeing,
            Dead,
            WaitingToRespawn
        };

        const LakituData& m_LakituData = GameData::GetInstance().GetLakituData();
        diji::Collider* m_PlayerColliderCompPtr = nullptr;
        std::shared_ptr<int> m_SpinyCount = std::make_shared<int>(0);
        LakituState m_State = LakituState::Starting;
        float m_MoveSpeed = 0.0f;
        float m_VerticalSpeed = 0.0f;
        float m_ThrowTimer = m_LakituData.throwInterval;
        float m_RespawnTimer = 0.0f;
        float m_LastCameraX = 0.0f;
        float m_CameraSpeed = 0.0f;
        float m_CameraSampleTimer = 0.0f;
        bool m_IsMovingRight = false;
        bool m_IsDucking = false;

        void UpdateHovering(float deltaTime);
        void UpdateMovement(float deltaTime);
        void UpdateThrowing(float deltaTime);
        void UpdateFleeing(float deltaTime) const;
        void UpdateDead(float deltaTime);
        void UpdateWaitingToRespawn(float deltaTime);
        void ThrowSpinyEgg() const;
        void Respawn();
        void Kill(float verticalSpeed);
        void SetDucking(bool isDucking);
        void UpdateFacing() const;
        void MoveBy(const sf::Vector2f& velocity, float deltaTime) const;
        [[nodiscard]] float CalculateSpeed(float distance, float cameraSpeed, bool isBehindPlayer) const;
        [[nodiscard]] bool IsFrenzyActive() const;
        [[nodiscard]] float GetCameraCenterX() const;
        [[nodiscard]] sf::FloatRect GetCameraBounds() const;
    };
}
