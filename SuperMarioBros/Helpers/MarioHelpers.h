#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class MarioHelpers
    {
    public:
        static const std::vector<int> s_StompPointsTable;
        [[nodiscard]] static bool DoesPlayerHitBottomOfBlock(const sf::Vector2f& playerCenter, const sf::FloatRect& blockAABB, const sf::Vector2f& normal);
        static void CheckForCollisionAboveBlock(const diji::Collider* collider);
        [[nodiscard]] static std::string GetStompPointsAsString(const int bounceMultiplier);
        
        static void SpawnCoinAboveBlock(const sf::Vector2f& colliderCenterPos);
    };
}
