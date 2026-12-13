#pragma once
#include "CollisionShape.h"
#include "DynamicAABBTree.h"
#include "../Components/Component.h"
#include "../Singleton/TimeSingleton.h"

#include <memory>
#include <stdexcept>

namespace diji 
{
    class Transform;
    
    class Collider final : public Component
    {
        friend class PhysicsWorld;
    public:
        explicit Collider(GameObject* ownerPtr) = delete;
        Collider() = delete;
        
        template <typename... Args>
        explicit Collider(GameObject* ownerPtr, const CollisionShape::ShapeType type, Args&&... args)
            : Component(ownerPtr), m_Type(type)
        {
            if constexpr (std::is_constructible_v<Circle, Args...>) // todo: look into how to fix other constructors being tested when using simple switch case
            {
                if (type == CollisionShape::ShapeType::CIRCLE)
                    m_Shape = std::make_unique<Circle>(std::forward<Args>(args)...);
            }
            if constexpr (std::is_constructible_v<Rect, Args...>)
            {
                if (type == CollisionShape::ShapeType::RECT)
                    m_Shape = std::make_unique<Rect>(std::forward<Args>(args)...);
            }
            if constexpr (std::is_constructible_v<Triangle, Args...>)
            {
                if (type == CollisionShape::ShapeType::TRIANGLE)
                    m_Shape = std::make_unique<Triangle>(std::forward<Args>(args)...);
            }

            if (m_Shape == nullptr)
                throw std::invalid_argument("Shape does not exist or invalid arguments for the specified shape type.");
        }

        ~Collider() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override;

        void FixedUpdate() override {}
        void Update() override {}
        void LateUpdate() override {}
        void SyncTransform();
        void SyncManualMove();
        [[nodiscard]] sf::Vector2f GetInterpolatedPosition() const;

        void OnDisable() override {}
        void OnDestroy() override;

        [[nodiscard]] CollisionShape* GetShape() const { return m_Shape.get(); }

        void SetVelocity(const sf::Vector2f& vel);
        [[nodiscard]] sf::Vector2f GetVelocity() const { return m_Velocity; }
        
        void ApplyImpulse(const sf::Vector2f& impulse) { m_Velocity += impulse; QueueWake(); }
        void ApplyForce(const sf::Vector2f& force) { m_NetForce += force; QueueWake(); }
        void SetMass(const float mass) { m_Mass = mass; }
        [[nodiscard]] float GetMass() const { return m_Mass; }
        
        void SetStatic(const bool isStatic) { m_IsStatic = isStatic; }
        [[nodiscard]] bool IsStatic() const { return m_IsStatic; }
        
        void SetAffectedByGravity(const bool isAffected) { m_AffectedByGravity = isAffected; }
        [[nodiscard]] bool IsAffectedByGravity() const { return m_AffectedByGravity; }
        
        [[nodiscard]] sf::Vector2f GetPosition() const;

        void SetKineticFriction(const float friction) { m_KineticFriction = std::clamp(friction, 0.0f, 1.0f); }
        [[nodiscard]] float GetKineticFriction() const { return m_StaticFriction; }

        void SetStaticFriction(const float friction) { m_StaticFriction = std::clamp(friction, 0.0f, 1.0f); }
        [[nodiscard]] float GetStaticFriction() const { return m_KineticFriction; }
        
        [[nodiscard]] sf::FloatRect GetAABB() const;
        [[nodiscard]] sf::FloatRect GetAABBAt(const sf::Vector2f& pos) const;

        void ClearNetForce() { m_NetForce = sf::Vector2f{ 0, 0 }; }
        [[nodiscard]] sf::Vector2f GetNetForce() const { return m_NetForce; }

        void SetRestitution(const float restitution) { m_Restitution = restitution; }
        [[nodiscard]] float GetRestitution() const { return m_Restitution; }

        void SetMaxVelocity(const sf::Vector2f& maxVel) { m_MaxVelocity = maxVel; }
        [[nodiscard]] sf::Vector2f GetMaxVelocity() const { return m_MaxVelocity; }

        void SetGenerateHitEvents(const bool generateHitEvent) { m_IsGenerateHitEvents = generateHitEvent; }
        [[nodiscard]] bool IsGenerateHitEvents() const { return m_IsGenerateHitEvents; }

        void SetIsMoveable(const bool isMoveable) { m_IsMoveable = isMoveable; }
        [[nodiscard]] bool IsMoveable() const { return m_IsMoveable; }

        void IgnoreCollider(const Collider* collider);
        void StopIgnoringCollider(const Collider* collider);
        [[nodiscard]] bool IsIgnoringCollider(const Collider* collider) const;
        void ClearAllIgnoredColliders();

        void OverlapCollider(const Collider* collider);
        [[nodiscard]] bool IsOverlappingCollider(const Collider* collider) const;
        void ClearOverlappedCollider(const Collider* collider);
        void ClearAllOverlappedCollider();

        void SetColliderActive(const bool isActive) { m_IsActive = isActive; }
        [[nodiscard]] bool IsColliderActive() const { return m_IsActive; }

        [[nodiscard]] CollisionShape::ShapeType GetShapeType() const { return m_Type; }
        [[nodiscard]] const GameObject* GetParent() const { return GetOwner(); }

        void ResizeCollider(const sf::Vector2f& size) const;
        void ResizeCollider(float radius) const;
        void SetColliderOffset(const sf::Vector2f& offset) const;
        
        // not a fan of string tags perhaps use enums?
        void SetTag (const std::string& tag) { m_Tag = tag; }
        [[nodiscard]] const std::string& GetTag() const { return m_Tag; }

        enum class CollisionResponse : uint8_t
        {
            Ignore = 0,
            Overlap,
            Block
        };
        
        void SetCollisionResponse(const CollisionResponse response) { m_CollisionResponse = response; }
        [[nodiscard]] CollisionResponse GetCollisionResponse() const { return m_CollisionResponse; }

        void SetIgnoreAllDynamicColliders(const bool ignore) { m_IsIgnoringDynamicColliders = ignore; }
        [[nodiscard]] bool IsIgnoringAllDynamicColliders() const { return m_IsIgnoringDynamicColliders; }

        void SetIsOnlyApplyingGroundFriction(const bool isApplied) { m_IsOnlyApplyingGroundFriction = isApplied; }
        [[nodiscard]]  bool IsOnlyApplyingGroundFriction() const { return m_IsOnlyApplyingGroundFriction; }

        void SetCanSleep(const bool canSleep) { m_CanSleep = canSleep; }
        [[nodiscard]] bool CanSleep() const { return m_CanSleep; }

        [[nodiscard]] sf::Vector2f GetSurfaceNormalAt(const sf::Vector2f& point) const;

        void RemoveDestroyedColliders(const std::unordered_set<const Collider*>& destroyedColliders);
        bool IsSleeping() const { return m_SleepState == SleepState::Sleeping; }
        bool IsAwake() const { return m_SleepState == SleepState::Awake; }
        bool IsPendingAwake() const { return m_SleepState == SleepState::PendingWake; }
        void QueueSleep() const { if (m_SleepState == SleepState::Awake) { m_SleepState = SleepState::PendingSleep;} }
        void QueueWake() const { if (m_SleepState == SleepState::Sleeping) { m_SleepState = SleepState::PendingWake; } }
        
    private:
        Transform* m_TransformCompPtr = nullptr;
        std::unordered_set<const Collider*> m_IgnoredColliders;
        std::unordered_set<const Collider*> m_CollidersToOverlap;
        CollisionShape::ShapeType m_Type;
        std::unique_ptr<CollisionShape> m_Shape;
        const TimeSingleton& m_TimeSingletonInstance = TimeSingleton::GetInstance();

        // physics settings
        CollisionResponse m_CollisionResponse = CollisionResponse::Block;

        // physics state
        sf::Vector2f m_Velocity{0.0f, 0.0f};
        sf::Vector2f m_MaxVelocity{std::numeric_limits<float>::max(), std::numeric_limits<float>::max()};
        sf::Vector2f m_NewPosition{ 0.0f, 0.0f };
        sf::Vector2f m_LastPosition{ 0.0f, 0.0f };
        sf::Vector2f m_NetForce{ 0.0f, 0.0f };
        mutable SleepState m_SleepState = SleepState::Awake;
        float m_SleepTimer = 0.0f;
        int32_t m_ProxyId = DynamicAABBTree::NULL_NODE;
        float m_Mass = 1.0f;
        float m_KineticFriction = 0.5f; // [0,1]
        float m_StaticFriction = 0.5f; // [0,1]
        float m_Restitution = 1.0f; // bounciness [0,1]
        bool m_IsStatic = false; // immovable object
        bool m_AffectedByGravity = true;
        bool m_IsGenerateHitEvents = false;
        bool m_IsMoveable = true;
        bool m_IsIgnoringDynamicColliders = false; // todo: this should be like Unreal collision settings instead
        bool m_IsActive = true;
        bool m_IsOnlyApplyingGroundFriction = false;
        bool m_CanSleep = true;
        bool m_IsInitialized = false;
  
        std::string m_Tag = "Untagged";

        void SetNewPosition(const sf::Vector2f& pos) { m_LastPosition = m_NewPosition; m_NewPosition = pos; }
    };
}

