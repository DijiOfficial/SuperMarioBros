#include "CollisionDispatcher.h"

#include "CollisionShape.h"
#include "CollisionsHelper.h"

diji::CollisionDispatcher::CollisionDispatcher()
{
    // Initialize lookup table
    collisionTable_[static_cast<int>(CollisionShape::ShapeType::CIRCLE)][static_cast<int>(CollisionShape::ShapeType::CIRCLE)] = HandleCircleCircle;
    collisionTable_[static_cast<int>(CollisionShape::ShapeType::CIRCLE)][static_cast<int>(CollisionShape::ShapeType::RECT)] = HandleCircleRect;
    collisionTable_[static_cast<int>(CollisionShape::ShapeType::RECT)][static_cast<int>(CollisionShape::ShapeType::CIRCLE)] = HandleCircleRect;
    collisionTable_[static_cast<int>(CollisionShape::ShapeType::RECT)][static_cast<int>(CollisionShape::ShapeType::RECT)] = HandleRectRect;
    // ... initialize remaining combinations
}

diji::PhysicsWorld::CollisionDetectionResult diji::CollisionDispatcher::Dispatch(Prediction& predictionA, Prediction& predictionB, const Collider* colliderA, const Collider* colliderB) const
{
    const auto dynamicAType = static_cast<int>(colliderA->GetShapeType());
    const auto dynamicBType = static_cast<int>(colliderB->GetShapeType());

    if (const auto handler = collisionTable_[dynamicAType][dynamicBType])
        return handler(predictionA, predictionB, colliderA, colliderB);

    throw std::runtime_error("No collision handler for given shape types.");
}

diji::PhysicsWorld::CollisionDetectionResult diji::CollisionDispatcher::HandleCircleCircle(Prediction& predA, Prediction& predB, const Collider* colliderA, const Collider* colliderB)
{
    return DispatchCollision<sf::CircleShape, sf::CircleShape>(predA, predB, colliderA, colliderB, CollisionsHelper::ProcessCircleToCircleCollision);
}

diji::PhysicsWorld::CollisionDetectionResult diji::CollisionDispatcher::HandleCircleRect(Prediction& predA, Prediction& predB, const Collider* colliderA, const Collider* colliderB)
{
    if (colliderA->GetShapeType() == CollisionShape::ShapeType::RECT) // swap to maintain circle first
        return DispatchCollision<sf::CircleShape, sf::RectangleShape>(predB, predA, colliderB, colliderA, CollisionsHelper::ProcessCircleToBoxCollision);  // NOLINT(readability-suspicious-call-argument)
    
    return DispatchCollision<sf::CircleShape, sf::RectangleShape>(predA, predB, colliderA, colliderB, CollisionsHelper::ProcessCircleToBoxCollision);
}

diji::PhysicsWorld::CollisionDetectionResult diji::CollisionDispatcher::HandleRectRect(Prediction& predA, Prediction& predB, const Collider* colliderA, const Collider* colliderB)
{
    return DispatchCollision<sf::RectangleShape, sf::RectangleShape>(predA, predB, colliderA, colliderB, CollisionsHelper::ProcessBoxToBoxCollision);
}