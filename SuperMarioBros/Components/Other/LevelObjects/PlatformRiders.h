#pragma once
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class PlatformRiders final
    {
    public:
        void Gather(const diji::Collider* platformCollider);
        [[nodiscard]] const diji::Collider* FindPlayer() const;
        [[nodiscard]] bool HasPlayer() const { return FindPlayer() != nullptr; }
        void Carry(const sf::Vector2f& delta);

    private:
        std::vector<const diji::Collider*> m_Candidates;
        float m_PlatformTop = 0.0f;
        float m_Tolerance = 0.0f;
        float m_LastDropDistance = 0.0f;
    };
}
