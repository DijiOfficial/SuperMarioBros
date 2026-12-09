#pragma once
#include "BaseEnemy.h"

#include <string>
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace superMarioBros
{
    class Hammer;

    class Bowser final : public BaseEnemy
    {
    public:
        explicit Bowser(diji::GameObject* ownerPtr, std::string deathTexture, const sf::Vector2i& deathFrameSize, const sf::Vector2i& deathFrame, const bool isHardMode, const BowserAttack attack) : BaseEnemy{ ownerPtr }, m_DeathTexture{ std::move(deathTexture) }, m_DeathFrameSize{ deathFrameSize }, m_DeathFrame{ deathFrame }, m_IsHardMode{ isHardMode }, m_Attack{ attack } {}
        ~Bowser() noexcept override = default;

        void Init() override;
        void OnEnable() override;
        void Start() override;
        void FixedUpdate() override;

        void OnHitEvent(const diji::Collider* other, const diji::CollisionInfo& hitInfo) override;
        void HandleStomp(const diji::Collider*, const std::string&) override {}
        void HandleBumpedBehavior(bool, const bool = true) override {}
        void Kill(bool, const bool = true) override {}

        void FreezeForAxe();
        void SetHead(const diji::GameObject* head);
        void TakeFireballHit(const diji::Collider* fireBall);

    private:
        struct HeldHammer
        {
            Hammer* hammer = nullptr;
            float holdTimer = 0.0f;
        };

        const BowserData& m_BowserData = GameData::GetInstance().GetBowserData();
        std::string m_DeathTexture;
        sf::Vector2i m_DeathFrameSize{};
        sf::Vector2i m_DeathFrame{};
        diji::Transform* m_PlayerTransformCompPtr = nullptr;
        sf::Vector2f m_HomePosition{};
        float m_PatrolRange = 0.0f;
        float m_JumpTimer = 0.0f;
        float m_BreathTimer = 0.0f;
        size_t m_BreathIndex = 0;
        std::vector<HeldHammer> m_HeldHammers;
        float m_HammerTimer = 0.0f;
        int m_HammerCount = 0;
        int m_HitsTaken = 0;
        bool m_IsMovingLeft = true;
        bool m_IsMouthOpen = false;
        bool m_IsFrozen = false;
        bool m_IsHardMode = false;
        bool m_IsFacingRight = false;
        diji::Transform* m_HeadTransformCompPtr = nullptr;
        diji::Collider* m_HeadColliderCompPtr = nullptr;
        const diji::Collider* m_LastFireBallHitPtr = nullptr;
        BowserAttack m_Attack = BowserAttack::Fire;

        void ApplyGravity(float deltaTime) const;
        void IgnoreMovingPlatforms() const;
        void UpdatePatrol();
        void UpdateJump(float deltaTime);
        void UpdateFireBreath(float deltaTime);
        void FacePlayer();
        void SetMouthOpen(bool isMouthOpen);
        void BreatheFire() const;
        void UpdateHammers(float deltaTime);
        void UpdateHeldHammers(float deltaTime);
        void SpawnHeldHammer();
        void DropHeldHammers();
        void OnHammerDestroyed();
        [[nodiscard]] sf::Vector2f GetHammerHoldPosition() const;
        void UpdateHitboxes() const;
        void Kill();
        [[nodiscard]] static float PickRandom(const std::vector<float>& values);
        [[nodiscard]] bool IsOnScreen() const;
    };
}
