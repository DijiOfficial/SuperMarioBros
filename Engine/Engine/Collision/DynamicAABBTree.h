#pragma once
#include <cstdint>
#include <vector>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Collider;

    class DynamicAABBTree final
    {
    public:
        DynamicAABBTree() = default;
        ~DynamicAABBTree() = default;

        DynamicAABBTree(const DynamicAABBTree& other) = delete;
        DynamicAABBTree(DynamicAABBTree&& other) = delete;
        DynamicAABBTree& operator=(const DynamicAABBTree& other) = delete;
        DynamicAABBTree& operator=(DynamicAABBTree&& other) = delete;
        
        static constexpr int32_t NULL_NODE = -1;
        static constexpr float AABB_MARGIN = 5.0f;
        static constexpr float DISPLACEMENT_MULTIPLIER = 4.0f;

        struct Node
        {
            sf::FloatRect aabb;
            Collider* collider = nullptr;
            int32_t parent = NULL_NODE;
            int32_t left = NULL_NODE;
            int32_t right = NULL_NODE;
            int32_t next = NULL_NODE;
            int32_t height = 0;

            [[nodiscard]] bool IsLeaf() const { return left == NULL_NODE; }
        };

        int32_t CreateProxy(const sf::FloatRect& aabb, Collider* collider);
        void DestroyProxy(int32_t proxyId);
        bool MoveProxy(int32_t proxyId, const sf::FloatRect& aabb, const sf::Vector2f& displacement);
        void Clear();

        void Query(const sf::FloatRect& queryAABB, std::vector<int32_t>& outProxies) const;
        void RayCast(const sf::Vector2f& origin, const sf::Vector2f& direction, float maxDistance, std::vector<int32_t>& outProxies) const;

        [[nodiscard]] Collider* GetCollider(const int32_t proxyId) const { return m_Nodes[proxyId].collider; }
        [[nodiscard]] int32_t GetNodeCapacity() const { return static_cast<int32_t>(m_Nodes.size()); }
        [[nodiscard]] bool IsProxyOf(const int32_t proxyId, const Collider* collider) const { return proxyId >= 0 && proxyId < GetNodeCapacity() && m_Nodes[proxyId].collider == collider; }

    private:
        static constexpr int32_t MAX_STACK_SIZE = 256;

        std::vector<Node> m_Nodes;
        int32_t m_Root = NULL_NODE;
        int32_t m_FreeList = NULL_NODE;

        int32_t AllocateNode();
        void FreeNode(int32_t nodeId);
        void InsertLeaf(int32_t leaf);
        void RemoveLeaf(int32_t leaf);
        void RefitAncestors(int32_t nodeId);
        int32_t Balance(int32_t nodeIdA);
        float ChildInsertCost(int32_t child, const sf::FloatRect& leafAABB) const;

        static sf::FloatRect FattenAABB(const sf::FloatRect& aabb, const sf::Vector2f& displacement);
        static sf::FloatRect ExpandAABB(const sf::FloatRect& aabb, float margin);
        static float Perimeter(const sf::FloatRect& aabb);
        static bool Contains(const sf::FloatRect& outer, const sf::FloatRect& inner);
        static bool RayIntersectsAABB(const sf::Vector2f& origin, const sf::Vector2f& invDir, float maxDistance, const sf::FloatRect& aabb);
    };
}
