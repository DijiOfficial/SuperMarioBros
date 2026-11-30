#include "CollisionShape.h"

#include "Collider.h"
#include "../Singleton/Helpers.h"

#include <algorithm>

std::vector<sf::Vector2f> diji::CollisionShape::GetCorners(const sf::RectangleShape& rect)
{
    std::vector<sf::Vector2f> corners;
    const sf::Transform& transform = rect.getTransform();

    corners.reserve(rect.getPointCount());
    for (size_t i = 0; i < rect.getPointCount(); ++i)
    {
        corners.push_back(transform.transformPoint(rect.getPoint(i)) + rect.getOrigin());
    }

    return corners;
}


std::vector<sf::Vector2f> diji::CollisionShape::GetAxes(const std::vector<sf::Vector2f>& corners)
{
    std::vector<sf::Vector2f> axes;
    for (size_t i = 0; i < corners.size(); ++i)
    {
        const sf::Vector2f p1 = corners[i];
        const sf::Vector2f p2 = corners[(i + 1) % corners.size()];
        const sf::Vector2f edge = p2 - p1;

        // todo: fast inverse sqrt?
        sf::Vector2f normal(-edge.y, edge.x);
        const float length = std::sqrt(normal.x * normal.x + normal.y * normal.y);
        if (length > 0.f)
            normal /= length;

        axes.push_back(normal);
    }
    return axes;
}

void diji::CollisionShape::ProjectOntoAxis(const std::vector<sf::Vector2f>& points, const sf::Vector2f& axis, float& min, float& max)
{
    min = max = points[0].x * axis.x + points[0].y * axis.y;
    for (size_t i = 1; i < points.size(); ++i)
    {
        const float projection = points[i].x * axis.x + points[i].y * axis.y;
        min = std::min(projection, min);
        max = std::max(projection, max);
    }
}

void diji::Rect::CollideWith(std::vector<CollisionInfo>& collisionsVec, const StaticColliderInfo& info, const sf::Vector2f& pos)
{
    const auto rectShape = dynamic_cast<const sf::RectangleShape*>(&GetShape());
    const auto other = dynamic_cast<const sf::RectangleShape*>(&info.collider->GetShape()->GetShape());
    if (!rectShape || !other)
    {
        throw std::runtime_error("Failed to get rectangle shape for collision detection.");
    }

    info.collider->GetShape()->HandleStaticCollisionWithRect(collisionsVec, *rectShape, pos, *other);
}

void diji::Rect::CollideWith(std::vector<CollisionInfo>& collisionsVec, const sf::FloatRect& staticAABB, const sf::FloatRect& predictedAABB)
{
    // This only works for non-rotated rectangles (AABB)
    const float leftA   = predictedAABB.position.x;
    const float rightA  = PhysicsWorld::Right(predictedAABB);
    const float topA    = predictedAABB.position.y;
    const float bottomA = PhysicsWorld::Bottom(predictedAABB);

    const float leftB   = staticAABB.position.x;
    const float rightB  = PhysicsWorld::Right(staticAABB);
    const float topB    = staticAABB.position.y;
    const float bottomB = PhysicsWorld::Bottom(staticAABB);
    
    const float overlapX = std::min(rightA, rightB) - std::max(leftA, leftB);
    const float overlapY = std::min(bottomA, bottomB) - std::max(topA, topB);
    
    if (overlapX > 0.f && overlapY > 0.f)
    {
        CollisionInfo collision;
        collision.hasCollision = true;
        
        // Choose smaller axis of penetration
        if (overlapX < overlapY)
        {
            // X-axis collision
            if (leftA < leftB)
            {
                // A is to the left of B, collision from left
                collision.normal = sf::Vector2f{-1.f, 0.f};
                collision.point  = sf::Vector2f{leftB, (topA + bottomA) * 0.5f};
            }
            else
            {
                // A is to the right of B, collision from right
                collision.normal = sf::Vector2f{1.f, 0.f};
                collision.point  = sf::Vector2f{rightB, (topA + bottomA) * 0.5f};
            }
    
            collision.tangent = sf::Vector2f{0.f, 1.f}; // Perpendicular to normal
            collision.penetration = overlapX;
        }
        else
        {
            // Y-axis collision
            if (topA < topB)
            {
                // A is above B, collision from top
                collision.normal = sf::Vector2f{0.f, -1.f};
                collision.point  = sf::Vector2f{(leftA + rightA) * 0.5f, topB};
            }
            else
            {
                // A is below B, collision from bottom
                collision.normal = sf::Vector2f{0.f, 1.f};
                collision.point  = sf::Vector2f{(leftA + rightA) * 0.5f, bottomB};
            }
    
            collision.tangent = sf::Vector2f{1.f, 0.f};
            collision.penetration = overlapY;
        }
    
        collisionsVec.push_back(collision);
    }
}

void diji::Rect::HandleStaticCollisionWithRect(std::vector<CollisionInfo>& collisionsVec, const sf::RectangleShape& movingShape, const sf::Vector2f& predictedPos, const sf::RectangleShape& staticShape)
{
    (void)collisionsVec;
    (void)movingShape;
    (void)predictedPos;
    (void)staticShape;

    // SAT for rotated rectangles not working quite right
    // Apply predicted position to moving shape transform
    sf::RectangleShape movedShape = movingShape;
    movedShape.setPosition(predictedPos);

    const auto cornersA = GetCorners(movedShape);
    const auto cornersB = GetCorners(staticShape);

    const auto axesA = GetAxes(cornersA);
    const auto axesB = GetAxes(cornersB);
    
    float minOverlap = std::numeric_limits<float>::max();
    sf::Vector2f smallestAxis;
    bool foundSeparation = false;
    
    // Test all axes from both shapes
    for (const auto& axis : axesA)
    {
        float minA, maxA, minB, maxB;
        ProjectOntoAxis(cornersA, axis, minA, maxA);
        ProjectOntoAxis(cornersB, axis, minB, maxB);
    
        if (maxA < minB || maxB < minA)
        {
            foundSeparation = true;
            break; // No collision
        }

        const float overlap = std::min(maxA, maxB) - std::max(minA, minB);
        if (overlap < minOverlap)
        {
            minOverlap = overlap;
            smallestAxis = axis;
        }
    }
    
    if (!foundSeparation)
    {
        for (const auto& axis : axesB)
        {
            float minA, maxA, minB, maxB;
            ProjectOntoAxis(cornersA, axis, minA, maxA);
            ProjectOntoAxis(cornersB, axis, minB, maxB);
    
            if (maxA < minB || maxB < minA)
            {
                foundSeparation = true;
                break; // No collision
            }

            const float overlap = std::min(maxA, maxB) - std::max(minA, minB);
            if (overlap < minOverlap)
            {
                minOverlap = overlap;
                smallestAxis = axis;
            }
        }
    }
    
    if (!foundSeparation)
    {
        CollisionInfo collision;
        collision.hasCollision = true;
        collision.normal = smallestAxis;
        collision.penetration = minOverlap;
        collision.tangent = sf::Vector2f(-smallestAxis.y, smallestAxis.x);
    
        // Estimate point of contact as center of overlap (approximation)
        collision.point = 0.5f * (movedShape.getPosition() + staticShape.getPosition());
    
        collisionsVec.push_back(collision);
    }
}

void diji::Rect::HandleStaticCollisionWithCircle(Circle&, const StaticColliderInfo&)
{
}

void diji::Rect::HandleStaticCollisionWithTriangle(Triangle&, const StaticColliderInfo&)
{
}

sf::Vector2f diji::Rect::GetSurfaceNormalAt(const sf::Vector2f& point) const
{
    // Compute distances to each face
    float leftDist   =  point.x - m_AABB.position.x;
    float rightDist  = m_AABB.position.x + m_AABB.size.x - point.x;
    float topDist    =  point.y - m_AABB.position.y;
    float bottomDist = m_AABB.position.y  + m_AABB.size.y - point.y;

    // Find the minimal penetration axis
    const float minDist = std::min({ leftDist, rightDist, topDist, bottomDist });

    if (Helpers::AreFloatEqual(minDist, leftDist))
        return {-1.f,  0.f};
    
    if (Helpers::AreFloatEqual(minDist, rightDist))
        return {1.f,  0.f};

    if (Helpers::AreFloatEqual(minDist, topDist))
        return {0.f, -1.f};
    
    return {0.f,  1.f};
}

sf::Vector2f diji::Triangle::GetSurfaceNormalAt(const sf::Vector2f&) const
{
    return {0, 0 }; // TODO
}

sf::Vector2f diji::Circle::GetSurfaceNormalAt(const sf::Vector2f& point) const
{
    // Vector from center to point
    const sf::Vector2f dir = point - m_Circle.getOrigin();
    const float length =  Helpers::LengthFast(dir);

    // Degenerate: arbitrarily choose up
    if (length == 0.f)
        return { 0.f, -1.f };
    
    return { dir.x / length, dir.y / length };
}
