#include "DynamicAABBTree.h"

#include "PhysicsWorld.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

int32_t diji::DynamicAABBTree::CreateProxy(const sf::FloatRect& aabb, Collider* collider)
{
    const int32_t proxyId = AllocateNode();

    m_Nodes[proxyId].aabb = FattenAABB(aabb, sf::Vector2f{ 0.0f, 0.0f });
    m_Nodes[proxyId].collider = collider;
    m_Nodes[proxyId].height = 0;

    InsertLeaf(proxyId);

    return proxyId;
}

void diji::DynamicAABBTree::DestroyProxy(const int32_t proxyId)
{
    RemoveLeaf(proxyId);
    FreeNode(proxyId);
}

bool diji::DynamicAABBTree::MoveProxy(const int32_t proxyId, const sf::FloatRect& aabb, const sf::Vector2f& displacement)
{
    const sf::FloatRect fatAABB = FattenAABB(aabb, displacement);
    const sf::FloatRect& treeAABB = m_Nodes[proxyId].aabb;

    if (Contains(treeAABB, aabb))
    {
        const sf::FloatRect hugeAABB = ExpandAABB(fatAABB, AABB_MARGIN * 4.0f);
        if (Contains(hugeAABB, treeAABB))
            return false;
    }

    RemoveLeaf(proxyId);
    m_Nodes[proxyId].aabb = fatAABB;
    InsertLeaf(proxyId);

    return true;
}

void diji::DynamicAABBTree::Clear()
{
    m_Nodes.clear();
    m_Root = NULL_NODE;
    m_FreeList = NULL_NODE;
}

void diji::DynamicAABBTree::Query(const sf::FloatRect& queryAABB, std::vector<int32_t>& outProxies) const
{
    outProxies.clear();

    if (m_Root == NULL_NODE)
        return;

    std::array<int32_t, MAX_STACK_SIZE> stack;
    int32_t stackCount = 0;
    stack[stackCount++] = m_Root;

    while (stackCount > 0)
    {
        const Node& node = m_Nodes[stack[--stackCount]];

        if (PhysicsWorld::AABBOverlap(node.aabb, queryAABB) == false)
            continue;

        if (node.IsLeaf())
        {
            outProxies.push_back(static_cast<int32_t>(&node - m_Nodes.data()));
            continue;
        }

        stack[stackCount++] = node.left;
        stack[stackCount++] = node.right;
    }
}

void diji::DynamicAABBTree::RayCast(const sf::Vector2f& origin, const sf::Vector2f& direction, const float maxDistance, std::vector<int32_t>& outProxies) const
{
    outProxies.clear();

    if (m_Root == NULL_NODE)
        return;

    const sf::Vector2f invDir
    {
        direction.x == 0.0f ? std::numeric_limits<float>::max() : 1.0f / direction.x,
        direction.y == 0.0f ? std::numeric_limits<float>::max() : 1.0f / direction.y
    };

    std::array<int32_t, MAX_STACK_SIZE> stack;
    int32_t stackCount = 0;
    stack[stackCount++] = m_Root;

    while (stackCount > 0)
    {
        const Node& node = m_Nodes[stack[--stackCount]];

        if (RayIntersectsAABB(origin, invDir, maxDistance, node.aabb) == false)
            continue;

        if (node.IsLeaf())
        {
            outProxies.push_back(static_cast<int32_t>(&node - m_Nodes.data()));
            continue;
        }

        stack[stackCount++] = node.left;
        stack[stackCount++] = node.right;
    }
}

int32_t diji::DynamicAABBTree::AllocateNode()
{
    if (m_FreeList == NULL_NODE)
    {
        m_FreeList = static_cast<int32_t>(m_Nodes.size());
        m_Nodes.emplace_back();
    }

    const int32_t nodeId = m_FreeList;
    m_FreeList = m_Nodes[nodeId].next;
    m_Nodes[nodeId] = Node{};

    return nodeId;
}

void diji::DynamicAABBTree::FreeNode(const int32_t nodeId)
{
    m_Nodes[nodeId].next = m_FreeList;
    m_Nodes[nodeId].collider = nullptr;
    m_Nodes[nodeId].height = -1;
    m_FreeList = nodeId;
}

void diji::DynamicAABBTree::InsertLeaf(const int32_t leaf)
{
    if (m_Root == NULL_NODE)
    {
        m_Root = leaf;
        m_Nodes[leaf].parent = NULL_NODE;
        return;
    }

    const sf::FloatRect leafAABB = m_Nodes[leaf].aabb;
    int32_t index = m_Root;

    while (m_Nodes[index].IsLeaf() == false)
    {
        const Node& node = m_Nodes[index];

        const float area = Perimeter(node.aabb);
        const float combinedArea = Perimeter(PhysicsWorld::UnionAABB(node.aabb, leafAABB));

        const float cost = 2.0f * combinedArea;
        const float inheritanceCost = 2.0f * (combinedArea - area);

        const float costLeft = ChildInsertCost(node.left, leafAABB) + inheritanceCost;
        const float costRight = ChildInsertCost(node.right, leafAABB) + inheritanceCost;

        if (cost < costLeft && cost < costRight)
            break;

        index = costLeft < costRight ? node.left : node.right;
    }

    const int32_t sibling = index;
    const int32_t oldParent = m_Nodes[sibling].parent;
    const int32_t newParent = AllocateNode();

    m_Nodes[newParent].parent = oldParent;
    m_Nodes[newParent].aabb = PhysicsWorld::UnionAABB(leafAABB, m_Nodes[sibling].aabb);
    m_Nodes[newParent].height = m_Nodes[sibling].height + 1;
    m_Nodes[newParent].left = sibling;
    m_Nodes[newParent].right = leaf;

    if (oldParent != NULL_NODE)
    {
        if (m_Nodes[oldParent].left == sibling)
            m_Nodes[oldParent].left = newParent;
        else
            m_Nodes[oldParent].right = newParent;
    }
    else
    {
        m_Root = newParent;
    }

    m_Nodes[sibling].parent = newParent;
    m_Nodes[leaf].parent = newParent;

    RefitAncestors(newParent);
}

void diji::DynamicAABBTree::RemoveLeaf(const int32_t leaf)
{
    if (leaf == m_Root)
    {
        m_Root = NULL_NODE;
        return;
    }

    const int32_t parent = m_Nodes[leaf].parent;
    const int32_t grandParent = m_Nodes[parent].parent;
    const int32_t sibling = m_Nodes[parent].left == leaf ? m_Nodes[parent].right : m_Nodes[parent].left;

    if (grandParent != NULL_NODE)
    {
        if (m_Nodes[grandParent].left == parent)
            m_Nodes[grandParent].left = sibling;
        else
            m_Nodes[grandParent].right = sibling;

        m_Nodes[sibling].parent = grandParent;
        FreeNode(parent);
        RefitAncestors(grandParent);
    }
    else
    {
        m_Root = sibling;
        m_Nodes[sibling].parent = NULL_NODE;
        FreeNode(parent);
    }

    m_Nodes[leaf].parent = NULL_NODE;
}

void diji::DynamicAABBTree::RefitAncestors(int32_t nodeId)
{
    while (nodeId != NULL_NODE)
    {
        nodeId = Balance(nodeId);

        Node& node = m_Nodes[nodeId];
        const Node& left = m_Nodes[node.left];
        const Node& right = m_Nodes[node.right];

        node.height = 1 + std::max(left.height, right.height);
        node.aabb = PhysicsWorld::UnionAABB(left.aabb, right.aabb);

        nodeId = node.parent;
    }
}

int32_t diji::DynamicAABBTree::Balance(const int32_t nodeIdA)
{
    Node& a = m_Nodes[nodeIdA];
    if (a.IsLeaf() || a.height < 2)
        return nodeIdA;

    const int32_t nodeIdB = a.left;
    const int32_t nodeIdC = a.right;
    Node& b = m_Nodes[nodeIdB];
    Node& c = m_Nodes[nodeIdC];

    const int32_t balance = c.height - b.height;

    if (balance > 1)
    {
        const int32_t nodeIdF = c.left;
        const int32_t nodeIdG = c.right;
        Node& f = m_Nodes[nodeIdF];
        Node& g = m_Nodes[nodeIdG];

        c.left = nodeIdA;
        c.parent = a.parent;
        a.parent = nodeIdC;

        if (c.parent != NULL_NODE)
        {
            if (m_Nodes[c.parent].left == nodeIdA)
                m_Nodes[c.parent].left = nodeIdC;
            else
                m_Nodes[c.parent].right = nodeIdC;
        }
        else
        {
            m_Root = nodeIdC;
        }

        if (f.height > g.height)
        {
            c.right = nodeIdF;
            a.right = nodeIdG;
            g.parent = nodeIdA;
            a.aabb = PhysicsWorld::UnionAABB(b.aabb, g.aabb);
            c.aabb = PhysicsWorld::UnionAABB(a.aabb, f.aabb);
            a.height = 1 + std::max(b.height, g.height);
            c.height = 1 + std::max(a.height, f.height);
        }
        else
        {
            c.right = nodeIdG;
            a.right = nodeIdF;
            f.parent = nodeIdA;
            a.aabb = PhysicsWorld::UnionAABB(b.aabb, f.aabb);
            c.aabb = PhysicsWorld::UnionAABB(a.aabb, g.aabb);
            a.height = 1 + std::max(b.height, f.height);
            c.height = 1 + std::max(a.height, g.height);
        }

        return nodeIdC;
    }

    if (balance < -1)
    {
        const int32_t nodeIdD = b.left;
        const int32_t nodeIdE = b.right;
        Node& d = m_Nodes[nodeIdD];
        Node& e = m_Nodes[nodeIdE];

        b.left = nodeIdA;
        b.parent = a.parent;
        a.parent = nodeIdB;

        if (b.parent != NULL_NODE)
        {
            if (m_Nodes[b.parent].left == nodeIdA)
                m_Nodes[b.parent].left = nodeIdB;
            else
                m_Nodes[b.parent].right = nodeIdB;
        }
        else
        {
            m_Root = nodeIdB;
        }

        if (d.height > e.height)
        {
            b.right = nodeIdD;
            a.left = nodeIdE;
            e.parent = nodeIdA;
            a.aabb = PhysicsWorld::UnionAABB(c.aabb, e.aabb);
            b.aabb = PhysicsWorld::UnionAABB(a.aabb, d.aabb);
            a.height = 1 + std::max(c.height, e.height);
            b.height = 1 + std::max(a.height, d.height);
        }
        else
        {
            b.right = nodeIdE;
            a.left = nodeIdD;
            d.parent = nodeIdA;
            a.aabb = PhysicsWorld::UnionAABB(c.aabb, d.aabb);
            b.aabb = PhysicsWorld::UnionAABB(a.aabb, e.aabb);
            a.height = 1 + std::max(c.height, d.height);
            b.height = 1 + std::max(a.height, e.height);
        }

        return nodeIdB;
    }

    return nodeIdA;
}

float diji::DynamicAABBTree::ChildInsertCost(const int32_t child, const sf::FloatRect& leafAABB) const
{
    const Node& node = m_Nodes[child];
    const float combinedArea = Perimeter(PhysicsWorld::UnionAABB(node.aabb, leafAABB));

    if (node.IsLeaf())
        return combinedArea;

    return combinedArea - Perimeter(node.aabb);
}

sf::FloatRect diji::DynamicAABBTree::FattenAABB(const sf::FloatRect& aabb, const sf::Vector2f& displacement)
{
    sf::FloatRect fatAABB = ExpandAABB(aabb, AABB_MARGIN);
    const sf::Vector2f extension = displacement * DISPLACEMENT_MULTIPLIER;

    if (extension.x < 0.0f)
        fatAABB.position.x += extension.x;

    if (extension.y < 0.0f)
        fatAABB.position.y += extension.y;

    fatAABB.size.x += std::abs(extension.x);
    fatAABB.size.y += std::abs(extension.y);

    return fatAABB;
}

sf::FloatRect diji::DynamicAABBTree::ExpandAABB(const sf::FloatRect& aabb, const float margin)
{
    return sf::FloatRect{ aabb.position - sf::Vector2f{ margin, margin }, aabb.size + sf::Vector2f{ margin * 2.0f, margin * 2.0f } };
}

float diji::DynamicAABBTree::Perimeter(const sf::FloatRect& aabb)
{
    return 2.0f * (aabb.size.x + aabb.size.y);
}

bool diji::DynamicAABBTree::Contains(const sf::FloatRect& outer, const sf::FloatRect& inner)
{
    return PhysicsWorld::Left(outer) <= PhysicsWorld::Left(inner) &&
           PhysicsWorld::Top(outer) <= PhysicsWorld::Top(inner) &&
           PhysicsWorld::Right(inner) <= PhysicsWorld::Right(outer) &&
           PhysicsWorld::Bottom(inner) <= PhysicsWorld::Bottom(outer);
}

bool diji::DynamicAABBTree::RayIntersectsAABB(const sf::Vector2f& origin, const sf::Vector2f& invDir, const float maxDistance, const sf::FloatRect& aabb)
{
    const float t1 = (PhysicsWorld::Left(aabb) - origin.x) * invDir.x;
    const float t2 = (PhysicsWorld::Right(aabb) - origin.x) * invDir.x;
    const float t3 = (PhysicsWorld::Top(aabb) - origin.y) * invDir.y;
    const float t4 = (PhysicsWorld::Bottom(aabb) - origin.y) * invDir.y;

    const float tEnter = std::max(std::min(t1, t2), std::min(t3, t4));
    const float tExit = std::min(std::max(t1, t2), std::max(t3, t4));

    return tExit >= 0.0f && tEnter <= tExit && tEnter <= maxDistance;
}
