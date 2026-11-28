#pragma once
#include "PhysicsWorld.h"

#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/ConvexShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

namespace diji
{
    class PhysicsWorld;

    // todo: fix theses classes and remove old collision system implementation
    class CollisionShape
    {
    public:
        enum class ShapeType : uint8_t { CIRCLE, RECT, TRIANGLE };

        CollisionShape() noexcept = default;
        virtual ~CollisionShape() noexcept = default;

        CollisionShape(const CollisionShape&) = delete;
        CollisionShape& operator=(const CollisionShape&) = delete;
        CollisionShape(CollisionShape&&) = delete;
        CollisionShape& operator=(CollisionShape&&) = delete;

        [[nodiscard]] const sf::FloatRect& GetAABB() const { return m_AABB; }
        // I tried using template but my brain fried
        // [[nodiscard]] virtual const sf::Shape& GetPredictedShape(const sf::Vector2f& pos) const = 0;
        [[nodiscard]] virtual const sf::Shape& GetShape() const = 0;
        [[nodiscard]] virtual sf::FloatRect GetLocalShapeBounds() const = 0;
        virtual void SetPosition(const sf::Vector2f& pos) = 0;
        virtual void SetRotation(const sf::Angle& angleDeg) = 0;

        // figure out how to restrict these functions so they can only be called through the collider class
        virtual void Resize(const sf::Vector2f&) {}
        virtual void Resize(const float) {}
        virtual void SetOffset(const sf::Vector2f&) {}

        // todo: take into account SFML inverted Y axis
        [[nodiscard]] virtual sf::Vector2f GetSurfaceNormalAt(const sf::Vector2f& p) const = 0;

        virtual void UpdateAABB(const sf::Vector2f& pos) = 0;
        void UpdateAABB(const float x, const float y) { UpdateAABB(sf::Vector2f{x, y}); }

        virtual void CollideWith(std::vector<CollisionInfo>& collisionsVec, const StaticColliderInfo& info, const sf::Vector2f& pos) = 0;
        virtual void CollideWith(std::vector<CollisionInfo>& collisionsVec, const sf::FloatRect& staticAABB, const sf::FloatRect& predictedAABB) = 0;

        virtual void HandleStaticCollisionWithRect(std::vector<CollisionInfo>& collisionsVec, const sf::RectangleShape& movingShape, const sf::Vector2f& predictedPos, const sf::RectangleShape& staticShape) = 0;
        virtual void HandleStaticCollisionWithCircle(class Circle& circle, StaticColliderInfo const& info) = 0;
        virtual void HandleStaticCollisionWithTriangle(class Triangle& triangle, StaticColliderInfo const& info) = 0;
        
    protected:
        explicit CollisionShape(const sf::FloatRect& aabb) noexcept : m_AABB(aabb) {}
        sf::FloatRect m_AABB;

        // todo: look into optimizing these functions
        static std::vector<sf::Vector2f> GetCorners(const sf::RectangleShape& rect);
        static std::vector<sf::Vector2f> GetAxes(const std::vector<sf::Vector2f>& corners);
        static void ProjectOntoAxis(const std::vector<sf::Vector2f>& points, const sf::Vector2f& axis, float& min, float& max);
    };
    
    class Circle final : public CollisionShape
    {
    public:
        explicit Circle(const float radius)
            : CollisionShape()
            , m_Circle{ radius }
        {
            // Center origin to make AABB centered by default (common for physics)
            m_Circle.setOrigin(sf::Vector2f{ radius, radius });
        }

        [[nodiscard]] const sf::Shape& GetShape() const override { return m_Circle; }
        [[nodiscard]] sf::FloatRect GetLocalShapeBounds() const override { return m_Circle.getGlobalBounds(); }
        void CollideWith(std::vector<CollisionInfo>&, const StaticColliderInfo&, const sf::Vector2f&) override {}
        void CollideWith(std::vector<CollisionInfo>&, const sf::FloatRect&, const sf::FloatRect&) override {}

        void SetPosition(const sf::Vector2f& pos) override { m_Circle.setPosition(pos); }
        void SetRotation(const sf::Angle& angleDeg) override { m_Circle.setRotation(angleDeg); }
        [[nodiscard]] sf::Vector2f GetSurfaceNormalAt(const sf::Vector2f& point) const override;
        void UpdateAABB(const sf::Vector2f& pos) override
        {
            m_Circle.setPosition(pos);
        }

    protected:
        void HandleStaticCollisionWithRect(std::vector<CollisionInfo>&, const sf::RectangleShape&, const sf::Vector2f&, const sf::RectangleShape&) override {}
        void HandleStaticCollisionWithCircle(Circle&, const StaticColliderInfo&) override {}
        void HandleStaticCollisionWithTriangle(Triangle&, const StaticColliderInfo&) override {}
    
    private:
        sf::CircleShape m_Circle;     
    };

    class Rect final : public CollisionShape
    {
    public:
        explicit Rect(const sf::Vector2f& size)
            : CollisionShape()
            , m_Rect{ size }
        {
            // center origin
            m_Rect.setOrigin(sf::Vector2f{ size.x * 0.5f, size.y * 0.5f });
        }

        [[nodiscard]] const sf::Shape& GetShape() const override { return m_Rect; }
        [[nodiscard]] sf::FloatRect GetLocalShapeBounds() const override { return m_Rect.getGlobalBounds(); }
        void CollideWith(std::vector<CollisionInfo>& collisionsVec, const StaticColliderInfo& info, const sf::Vector2f& pos) override;
        void CollideWith(std::vector<CollisionInfo>& collisionsVec, const sf::FloatRect& staticAABB, const sf::FloatRect& predictedAABB) override;

        void HandleStaticCollisionWithRect(std::vector<CollisionInfo>& collisionsVec, const sf::RectangleShape& movingShape, const sf::Vector2f& predictedPos, const sf::RectangleShape& staticShape) override;
        void HandleStaticCollisionWithCircle(Circle&, const StaticColliderInfo&) override;
        void HandleStaticCollisionWithTriangle(Triangle&, const StaticColliderInfo&) override;
        void SetPosition(const sf::Vector2f& pos) override { m_Rect.setPosition(pos); }
        void SetRotation(const sf::Angle& angleDeg) override { m_Rect.setRotation(angleDeg); }
        [[nodiscard]] sf::Vector2f GetSurfaceNormalAt(const sf::Vector2f& point) const override;
        void Resize(const sf::Vector2f& size) override
        {
            m_Rect.setSize(size);
            UpdateOrigin();
        }

        void SetOffset(const sf::Vector2f& offset) override
        {
            m_Offset = offset;
            UpdateOrigin();
        }

        void UpdateAABB(const sf::Vector2f& pos) override
        {
            m_Rect.setPosition(pos);
        }

    private:
        sf::RectangleShape m_Rect;
        sf::Vector2f m_Offset{ 0.0f, 0.0f };

        void UpdateOrigin() { m_Rect.setOrigin(m_Rect.getSize() * 0.5f - m_Offset); }
    };

    class Triangle final : public CollisionShape
    {
    public:
        explicit Triangle(const sf::Vector2f& a, const sf::Vector2f& b, const sf::Vector2f& c)
            : CollisionShape()
            , m_Triangle{ 3 }
        {
            m_Triangle.setPoint(0, a);
            m_Triangle.setPoint(1, b);
            m_Triangle.setPoint(2, c);

            // set origin to centroid for easier transforms:
            const sf::Vector2f centroid{ (a.x + b.x + c.x) / 3.0f, (a.y + b.y + c.y) / 3.0f };
            m_Triangle.setOrigin(centroid);
        }

        [[nodiscard]] const sf::Shape& GetShape() const override { return m_Triangle; }
        [[nodiscard]] sf::FloatRect GetLocalShapeBounds() const override { return m_Triangle.getGlobalBounds(); }
        [[nodiscard]] sf::Vector2f GetSurfaceNormalAt(const sf::Vector2f&) const override;

        void CollideWith(std::vector<CollisionInfo>&, const StaticColliderInfo&, const sf::Vector2f&) override {}
        void CollideWith(std::vector<CollisionInfo>&, const sf::FloatRect&, const sf::FloatRect&) override {}

        void HandleStaticCollisionWithRect(std::vector<CollisionInfo>&, const sf::RectangleShape&, const sf::Vector2f&, const sf::RectangleShape&) override {}
        void HandleStaticCollisionWithCircle(Circle&, const StaticColliderInfo&) override {}
        void HandleStaticCollisionWithTriangle(Triangle&, const StaticColliderInfo&) override {}
        void SetPosition(const sf::Vector2f& pos) override { m_Triangle.setPosition(pos); }
        void SetRotation(const sf::Angle& angleDeg) override { m_Triangle.setRotation(angleDeg); }
        void UpdateAABB(const sf::Vector2f& pos) override
        {
            m_Triangle.setPosition(pos);
        }
        
    private:
        sf::ConvexShape m_Triangle;
    };
}
