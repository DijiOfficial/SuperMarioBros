#include "PhysicsWorld.h"

#include "Collider.h"
#include "CollisionDispatcher.h"
#include "CollisionsHelper.h"
#include "../Core/GameObject.h"
#include "../Singleton/Helpers.h"

#include <stdexcept>
#include <cmath>

void diji::PhysicsWorld::Reset()
{
    m_DynamicColliders = std::vector<Collider*>();
    m_ActiveTriggers = std::vector<TriggerPair>();
    m_PreviousFrameTriggers = std::vector<TriggerPair>();
    m_HitEventTriggers = std::vector<TriggerPair>();
    m_Predictions = std::vector<Prediction>();
    m_SleepingColliders = std::unordered_set<SleepingCollider, SleepingColliderHash, SleepingColliderEqual>();
    m_StaticTree.Clear();
    m_DynamicTree.Clear();
    m_PredictionIndexByProxy = std::vector<int32_t>();
}

void diji::PhysicsWorld::AddCollider(Collider* collider)
{
    if (collider == nullptr)
        throw std::runtime_error("Ya done did fucked up");

    if (collider->IsStatic())
    {
        if (m_StaticTree.IsProxyOf(collider->m_ProxyId, collider) == false)
            collider->m_ProxyId = m_StaticTree.CreateProxy(collider->GetAABB(), collider);
    }
    else
    {
        if (std::ranges::find(m_DynamicColliders, collider) == m_DynamicColliders.end())
        {
            m_DynamicColliders.emplace_back(collider);
            collider->m_ProxyId = m_DynamicTree.CreateProxy(collider->GetAABB(), collider);
        }
    }
}

void diji::PhysicsWorld::RemoveCollider(Collider* collider)
{
    if (std::erase(m_DynamicColliders, collider) > 0)
    {
        m_DynamicTree.DestroyProxy(collider->m_ProxyId);
        collider->m_ProxyId = DynamicAABBTree::NULL_NODE;
    }
    else if (m_StaticTree.IsProxyOf(collider->m_ProxyId, collider))
    {
        m_StaticTree.DestroyProxy(collider->m_ProxyId);
        collider->m_ProxyId = DynamicAABBTree::NULL_NODE;
    }

    if (const auto sleepingColliderIt = m_SleepingColliders.find(collider); sleepingColliderIt != m_SleepingColliders.end())
        m_SleepingColliders.erase(sleepingColliderIt);
        
    RemoveFromTriggerLists(collider);
}

void diji::PhysicsWorld::FixedUpdate()
{
    for (Collider* collider : m_DynamicColliders)
        collider->SyncManualMove();

    if (m_IsEnabled == false)
        return;
    
    // Phase 1: Predict movement
    m_Predictions.clear();
    PredictMovement(m_Predictions);

    // Phase 2: Detect collisions using predicted positions
    UpdateDynamicTree(m_Predictions);
    DetectCollisions(m_Predictions);

    // Phase 2.1: Filter aligned boxes
    for (Prediction& prediction : m_Predictions)
        CollisionsHelper::FilterAlignedBoxCollisions(prediction);
    
    // Phase 2.2: Generate new events list
    GenerateEvents(m_Predictions);

    // Phase 3: Resolve collisions and apply friction
    for (Prediction& prediction : m_Predictions)
    {
        if (prediction.collider->IsMoveable() == false) continue;

        sf::Vector2f totalCorrection{ 0.0f, 0.0f };
        for (const CollisionInfo& collision : prediction.collisionInfoVec)
        {
            if (collision.hasCollision == false) continue;

            const sf::Vector2f correction = ResolveCollision(prediction, collision);
            if (std::abs(correction.x) > std::abs(totalCorrection.x))
                totalCorrection.x = correction.x;
            if (std::abs(correction.y) > std::abs(totalCorrection.y))
                totalCorrection.y = correction.y;
        }
        prediction.pos += totalCorrection;

        ApplyFrictionOnce(prediction);
    }

    // Phase 4: Update final state
    for (Prediction& prediction : m_Predictions)
    {
        if (prediction.collider->IsMoveable() == false)
            continue;

        UpdateFinalPosition(prediction);
    }

    SyncDynamicProxies(m_Predictions);

    ProcessTriggerEvents();
}

void diji::PhysicsWorld::LateFixedUpdate() const
{
    if (m_IsEnabled == false)
        return;
    
    // todo: multi thread
    const float dt = m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    for (const auto& collider : m_DynamicColliders)
    {
        if (collider->IsSleeping() || collider->CanSleep() == false)
            continue;

        const auto velocity = collider->GetVelocity();
        const float speedSquared = velocity.x * velocity.x + velocity.y * velocity.y;

        if (speedSquared < SLEEP_VELOCITY_SQUARED)
        {
            collider->m_SleepTimer += dt;

            if (collider->m_SleepTimer >= SLEEP_TIME)
                collider->QueueSleep();
        }
        else
        {
            collider->m_SleepTimer = 0.0f;
        }
    }
}

void diji::PhysicsWorld::EndFrameUpdate()
{
    if (m_IsEnabled == false)
        return;
    
    // todo: multihtread
    for (Collider* collider : m_DynamicColliders)
    {
        switch (collider->m_SleepState)
        {
        case SleepState::PendingSleep:
            collider->SetVelocity({0.0f, 0.0f});
            collider->ClearNetForce();
            collider->m_SleepState = SleepState::Sleeping;
            m_DynamicTree.MoveProxy(collider->m_ProxyId, collider->GetAABB(), sf::Vector2f{ 0.0f, 0.0f });
            m_SleepingColliders.insert({.collider = collider, .prediction = { .collider= collider, .AABB= collider->GetAABB(), .pos= collider->GetPosition(), .vel= sf::Vector2f{ 0.0f, 0.0f }, .collisionInfoVec={} } });
            break;

        case SleepState::PendingWake:
            collider->m_SleepState = SleepState::Awake;
            collider->m_SleepTimer = 0.0f;
            if (auto it = m_SleepingColliders.find(collider); it != m_SleepingColliders.end())
                m_SleepingColliders.erase(it);
            break;

        case SleepState::Awake:
        case SleepState::Sleeping:
            break;
        }
    }
}

std::optional<diji::RaycastHit> diji::PhysicsWorld::Raycast(const sf::Vector2f& origin, const sf::Vector2f& direction, const float maxDistance, const Collider* collider, const bool ignoreOverlapColliders) const
{
    if (m_IsEnabled == false)
        return std::nullopt;
    
    std::optional<RaycastHit> closestHit;
    float closestDist = maxDistance;
    
    const sf::Vector2f invDir
    {
        direction.x == 0.0f ? std::numeric_limits<float>::max() : 1.0f / direction.x,
        direction.y == 0.0f ? std::numeric_limits<float>::max() : 1.0f / direction.y
    };

    auto testCollider = [&](const Collider* col, const sf::FloatRect& rect)
    {
        if (ignoreOverlapColliders && col->GetCollisionResponse() == Collider::CollisionResponse::Overlap)
            return;

        // Slab method: x slabs
        const float minX = rect.position.x;
        const float maxX = rect.position.x + rect.size.x;
        const float t1 = (minX - origin.x) * invDir.x;
        const float t2 = (maxX - origin.x) * invDir.x;
        float tEnter = std::min(t1, t2);
        float tExit  = std::max(t1, t2);

        // y slabs
        const float minY = rect.position.y;
        const float maxY = rect.position.y + rect.size.y;
        const float t3 = (minY - origin.y) * invDir.y;
        const float t4 = (maxY - origin.y) * invDir.y;
        
        tEnter = std::max(tEnter, std::min(t3, t4));
        tExit  = std::min(tExit,  std::max(t3, t4));

        if (tExit < 0.0f || tEnter > tExit) return;

        const float hitParam = (tEnter >= 0.0f ? tEnter : tExit);
        if (hitParam < 0.0f || hitParam > closestDist) return;

        const sf::Vector2f hitPoint = origin + direction * hitParam;
        
        const sf::Vector2f deltaToHit = hitPoint - origin;
        const float actualDistance = Helpers::LengthFast(deltaToHit);
        
        if (actualDistance > closestDist) return;

        const sf::Vector2f normal = col->GetSurfaceNormalAt(hitPoint);

        RaycastHit hit;
        hit.collider            = col;
        hit.info.point          = hitPoint;
        hit.info.normal         = normal;
        hit.distance            = actualDistance;  // Use actual pixel distance
        hit.info.hasCollision   = true;
        hit.info.penetration    = 0.0f;
        hit.info.tangent        = sf::Vector2f{0.0f, 0.0f};
        hit.info.normalImpulse  = 0.0f;
        hit.info.trigger        = collider;
        hit.info.other          = col;
        
        closestDist = actualDistance;
        closestHit = hit;
    };

    // 1) Dynamic colliders
    m_DynamicTree.RayCast(origin, direction, maxDistance, m_RaycastCandidates);
    for (const int32_t proxyId : m_RaycastCandidates)
    {
        const Collider* col = m_DynamicTree.GetCollider(proxyId);
        if (collider == nullptr || col == collider || collider->IsIgnoringCollider(col))
            continue;

        testCollider(col, col->GetAABB());
    }

    // 2) Static colliders
    m_StaticTree.RayCast(origin, direction, maxDistance, m_RaycastCandidates);
    for (const int32_t proxyId : m_RaycastCandidates)
    {
        const Collider* colliderPtr = m_StaticTree.GetCollider(proxyId);
        if (colliderPtr == nullptr || collider == nullptr || colliderPtr == collider || collider->IsIgnoringCollider(colliderPtr))
            continue;

        testCollider(colliderPtr, colliderPtr->GetAABB());
    }

    return closestHit;
}

void diji::PhysicsWorld::OverlapAABB(const sf::FloatRect& area, std::vector<const Collider*>& outColliders, const Collider* collider) const
{
    outColliders.clear();

    if (m_IsEnabled == false)
        return;

    auto collectOverlaps = [&](const DynamicAABBTree& tree)
    {
        tree.Query(area, m_OverlapCandidates);
        for (const int32_t proxyId : m_OverlapCandidates)
        {
            const Collider* other = tree.GetCollider(proxyId);
            if (other == collider) continue;
            if (collider != nullptr && collider->IsIgnoringCollider(other)) continue;
            if (AABBOverlap(area, other->GetAABB()) == false) continue;

            outColliders.push_back(other);
        }
    };

    collectOverlaps(m_DynamicTree);
    collectOverlaps(m_StaticTree);
}

void diji::PhysicsWorld::GenerateEvents(const std::vector<Prediction>& predictionsVec)
{
    for (const Prediction& prediction : predictionsVec)
        for (const CollisionInfo& info : prediction.collisionInfoVec)
        {
            if (info.hasHitEvent)
                m_HitEventTriggers.push_back({ .trigger= info.trigger, .other= info.other, .hitInfo= info });
        }
}

void diji::PhysicsWorld::RemoveFromTriggerLists(Collider* collider)
{
    auto removeFromActive = [collider](const TriggerPair& pair)
    {
        return pair.trigger == collider || pair.other == collider;
    };
    std::erase_if(m_ActiveTriggers, removeFromActive);
    
    std::erase_if(m_PreviousFrameTriggers, removeFromActive);
    
    std::erase_if(m_HitEventTriggers, removeFromActive);
}

void diji::PhysicsWorld::ProcessTriggerEvents()
{
    std::vector<TriggerPair> stayingTriggers;
    for (const auto& trigger : m_ActiveTriggers)
    {
        if (std::ranges::find(m_PreviousFrameTriggers, trigger) == m_PreviousFrameTriggers.end())
            NotifyTriggerEvent(trigger, EventType::Enter);
        else
            stayingTriggers.push_back(trigger);
    }

    for (const auto& trigger : m_PreviousFrameTriggers)
    {
        if (std::ranges::find(m_ActiveTriggers, trigger) == m_ActiveTriggers.end())
        {
            NotifyTriggerEvent(trigger, EventType::Exit);
        }
    }

    for (const TriggerPair& trigger : stayingTriggers)
    {
        NotifyTriggerEvent(trigger, EventType::Stay);
    }

    for (const auto& trigger : m_HitEventTriggers)
    {
        NotifyHitEvent(trigger, EventType::Hit);
    }

    m_PreviousFrameTriggers.swap(m_ActiveTriggers);
    m_ActiveTriggers.clear();
    m_HitEventTriggers.clear();
}

void diji::PhysicsWorld::NotifyTriggerEvent(const TriggerPair& trigger, const EventType eventType)
{
    if (auto* triggerGameObject = trigger.trigger->GetParent())
        triggerGameObject->NotifyTriggerEvent(trigger.other, eventType, trigger.hitInfo);
    
    if (auto* otherGameObject = trigger.other->GetParent())
        otherGameObject->NotifyTriggerEvent(trigger.trigger, eventType, trigger.hitInfo);
}

void diji::PhysicsWorld::NotifyHitEvent(const TriggerPair& trigger, const EventType eventType)
{
    if (auto* triggerGameObject = trigger.trigger->GetParent())
        triggerGameObject->NotifyTriggerEvent(trigger.other, eventType, trigger.hitInfo);
}

void diji::PhysicsWorld::PredictMovement(std::vector<Prediction>& predictionsVec) const
{
    const float dt = m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    predictionsVec.reserve(m_DynamicColliders.size());

    for (auto* collider : m_DynamicColliders)
    {
        if (collider == nullptr) continue;
        if (collider->IsColliderActive() == false) continue;
        if (collider->IsSleeping()) continue; // todo: ideally if sleeping it would check for gravity

        sf::Vector2f forcesApplied = collider->GetNetForce() / collider->GetMass();
        sf::Vector2f vel = collider->GetVelocity();
        if (collider->IsAffectedByGravity())
            forcesApplied += m_Gravity;

        vel += forcesApplied * dt;

        sf::Vector2f proposedPos = collider->GetParent()->GetObjectPosition() + vel * dt;
        const auto predictedAabb = collider->GetAABBAt(proposedPos);

        predictionsVec.push_back({ .collider= collider, .AABB= predictedAabb, .pos= proposedPos, .vel= vel, .collisionInfoVec={} });
    }
}

void diji::PhysicsWorld::UpdateDynamicTree(const std::vector<Prediction>& predictionsVec)
{
    for (const Prediction& prediction : predictionsVec)
        m_DynamicTree.MoveProxy(prediction.collider->m_ProxyId, prediction.AABB, prediction.vel * m_TimeSingletonInstance.GetFixedUpdateDeltaTime());

    m_PredictionIndexByProxy.assign(static_cast<size_t>(m_DynamicTree.GetNodeCapacity()), -1);
    for (size_t i = 0; i < predictionsVec.size(); ++i)
        m_PredictionIndexByProxy[predictionsVec[i].collider->m_ProxyId] = static_cast<int32_t>(i);
}

void diji::PhysicsWorld::SyncDynamicProxies(const std::vector<Prediction>& predictionsVec)
{
    for (const Prediction& prediction : predictionsVec)
    {
        const Collider* collider = prediction.collider;
        const sf::FloatRect finalAABB = collider->GetAABBAt(collider->GetParent()->GetObjectPosition());

        m_DynamicTree.MoveProxy(collider->m_ProxyId, UnionAABB(collider->GetAABB(), finalAABB), prediction.vel * m_TimeSingletonInstance.GetFixedUpdateDeltaTime());
    }
}

void diji::PhysicsWorld::DetectCollisions(std::vector<Prediction>& predictionsVec)
{
    // todo: I believe this can be multithreaded?
    // step 1: take out m_ActiveTriggers out of the loops  -> thread_local std::vector<TriggerEvent> localTriggers; + merge
    // step 2: same thing with additionalPredictions -> thread local + merge
    // step 3: predictionsVec' collisionsVec cannot be modified in the loop, need to keep track of each collision and associate it with the correct prediction after the loop
    // step 4: in the same essence as step 3, collisionsVec.back() is unsafe therefore handling the collisionVec in the loop then associating it with the correct prediction after the loop is safer
    // step 5: Queue Wake has to be done outside the loop as well. This will go with step 2
    std::vector<Prediction> additionalPredictions;
    const size_t& size = predictionsVec.size(); 
    for (size_t i = 0; i < size; ++i)
    {
        auto& [colliderPtr, predictedAABB, pos, vel, collisionsVec] = predictionsVec[i];
        if (colliderPtr->IsColliderActive() == false) continue;

        if (colliderPtr->GetCollisionResponse() == Collider::CollisionResponse::Ignore)
            continue;
        
        // STATIC COLLISIONS: Check against all static colliders
        m_StaticTree.Query(predictedAABB, m_CandidateProxies);
        for (const int32_t proxyId : m_CandidateProxies)
        {
            const Collider* staticCollider = m_StaticTree.GetCollider(proxyId);
            if (staticCollider->IsColliderActive() == false) continue;
            if (colliderPtr->IsIgnoringCollider(staticCollider) || staticCollider->IsIgnoringCollider(colliderPtr)) continue;
            if (AABBOverlap(predictedAABB, staticCollider->GetAABB()) == false) continue;
            
            const auto [Overlap, Hit] = HandleStaticCollisions(predictionsVec[i], staticCollider);
            
            if (Overlap)
                m_ActiveTriggers.push_back({.trigger = colliderPtr, .other = staticCollider, .hitInfo = collisionsVec.back()});
            
            if (Hit == false || colliderPtr->IsGenerateHitEvents() == false)
                continue;
            
            auto& info = collisionsVec.back();
            info.trigger = colliderPtr;
            info.other = staticCollider;
            info.hasHitEvent = Hit;
        }

        if (colliderPtr->IsIgnoringAllDynamicColliders())
            continue;
        
        m_DynamicTree.Query(predictedAABB, m_CandidateProxies);
        m_DynamicCandidates.clear();
        m_SleepingCandidates.clear();

        for (const int32_t proxyId : m_CandidateProxies)
        {
            Collider* candidate = m_DynamicTree.GetCollider(proxyId);
            if (candidate == colliderPtr) continue;

            if (const int32_t predictionIndex = m_PredictionIndexByProxy[proxyId]; predictionIndex > static_cast<int32_t>(i))
                m_DynamicCandidates.push_back(static_cast<size_t>(predictionIndex));

            if (candidate->IsSleeping() || candidate->IsPendingAwake())
                m_SleepingCandidates.push_back(candidate);
        }

        std::ranges::sort(m_DynamicCandidates);

        // DYNAMIC COLLISIONS: Check against remaining dynamic colliders (avoid duplicates)
        for (const size_t j : m_DynamicCandidates)
        {
            Prediction& otherPrediction = predictionsVec[j];
            if (otherPrediction.collider->IsColliderActive() == false) continue;
            if (otherPrediction.collider->GetCollisionResponse() == Collider::CollisionResponse::Ignore) continue;
            if (otherPrediction.collider->IsIgnoringAllDynamicColliders()) continue;
            if (colliderPtr->IsIgnoringCollider(otherPrediction.collider) || otherPrediction.collider->IsIgnoringCollider(colliderPtr)) continue;
            if (AABBOverlap(predictedAABB, otherPrediction.AABB) == false) continue;
            
            const auto [Overlap, Hit] = HandleDynamicCollisions(predictionsVec[i], otherPrediction);

            if (Overlap)
                m_ActiveTriggers.push_back({.trigger= colliderPtr, .other= otherPrediction.collider, .hitInfo= collisionsVec.back()});
            
            if (Hit == false)
                continue;
            
            if (colliderPtr->IsGenerateHitEvents())
            {
                auto& info = collisionsVec.back();
                info.trigger = colliderPtr;
                info.other = otherPrediction.collider;
                info.hasHitEvent = Hit;
            }
            
            if (otherPrediction.collider->IsGenerateHitEvents())
            {
                auto& otherInfo = otherPrediction.collisionInfoVec.back();
                otherInfo.trigger = otherPrediction.collider;
                otherInfo.other = colliderPtr;
                otherInfo.hasHitEvent = Hit;
            }
        }

        // SLEEPING COLLISIONS: Check against sleeping colliders
        for (Collider* collider : m_SleepingCandidates)
        {
            const auto sleepingIt = m_SleepingColliders.find(collider);
            if (sleepingIt == m_SleepingColliders.end()) continue;

            const Prediction& prediction = sleepingIt->prediction;
            if (collider->IsColliderActive() == false) continue;
            if (collider->GetCollisionResponse() == Collider::CollisionResponse::Ignore) continue;
            if (collider->IsIgnoringAllDynamicColliders()) continue;
            if (colliderPtr->IsIgnoringCollider(collider) || collider->IsIgnoringCollider(colliderPtr)) continue;
            if (AABBOverlap(predictedAABB, prediction.AABB) == false)
                continue;

            Prediction sleepingPrediction = prediction;
            const auto [Overlap, Hit] = HandleDynamicCollisions(predictionsVec[i], sleepingPrediction);

            if (Overlap == false && Hit == false)
                continue;
            
            if (Overlap)
                m_ActiveTriggers.push_back({.trigger= colliderPtr, .other= collider, .hitInfo= collisionsVec.back()});
            
            if (Hit)
            {
                if (colliderPtr->IsGenerateHitEvents())
                {
                    auto& info = collisionsVec.back();
                    info.trigger = colliderPtr;
                    info.other = collider;
                    info.hasHitEvent = Hit;
                }
                
                if (collider->IsGenerateHitEvents())
                {
                    auto& otherInfo = sleepingPrediction.collisionInfoVec.back();
                    otherInfo.trigger = collider;
                    otherInfo.other = colliderPtr;
                    otherInfo.hasHitEvent = Hit;
                }
            }

            if (collider->IsPendingAwake()) // todo: handle this better. Sleeping colliders should deal with every hit like any other collider this frame
                continue;
            
            collider->QueueWake(); // maybe not needed?
            additionalPredictions.emplace_back(std::move(sleepingPrediction));
        }
    }

    if (additionalPredictions.empty() == false)
    {
        predictionsVec.reserve(predictionsVec.size() + additionalPredictions.size());
        predictionsVec.insert(predictionsVec.end(), std::make_move_iterator(additionalPredictions.begin()), std::make_move_iterator(additionalPredictions.end()));
    }
}

// todo: ultimately this model is too slow, from the creation of the quadtree to avoiding duplicate checks it doesn't work well
// void diji::PhysicsWorld::DetectCollisions(std::vector<Prediction>& predictionsVec)
// {
//     std::unordered_set<std::pair<const Collider*, const Collider*>, PairHash> testedPairs;
//     testedPairs.reserve(1024);
//     
//     if (!m_QuadTree)
//         m_QuadTree = std::make_unique<QuadTree>(m_WorldBounds);
//     
//     std::unordered_map<const Collider*, size_t> predictionIndex;
//     predictionIndex.reserve(predictionsVec.size());
//     for (size_t i = 0; i < predictionsVec.size(); ++i)
//     {
//         predictionIndex.emplace(predictionsVec[i].collider, i);
//     }
//
//     auto makePair = [](const Collider* a, const Collider* b)
//     {
//         return (a < b) ? std::make_pair(a, b) : std::make_pair(b, a);
//     };
//
//     // Query quadtree for clusters containing both dynamic and static colliders
//     const auto clusters = m_QuadTree->Query(m_DynamicColliders, m_StaticInfos);
//
//     // For each cluster, first test dynamic-dynamic pairs, then dynamic-static pairs
//     for (const auto& [dynamic, statics] : clusters)
//     {
//         // --- dynamic-dynamic (pairwise) ---
//         const size_t dynCount = dynamic.size();
//         for (size_t a = 0; a < dynCount; ++a)
//         {
//             const Collider* aCol = dynamic[a];
//             // find prediction index for a
//             const auto ita = predictionIndex.find(aCol);
//             if (ita == predictionIndex.end()) continue; // not a dynamic prediction (defensive)
//             Prediction& predA = predictionsVec[ita->second];
//             if (!predA.collider->IsActive()) continue;
//
//             for (size_t b = a + 1; b < dynCount; ++b)
//             {
//                 const Collider* bCol = dynamic[b];
//                 const auto itb = predictionIndex.find(bCol);
//                 if (itb == predictionIndex.end()) continue;
//                 Prediction& predB = predictionsVec[itb->second];
//                 if (!predB.collider->IsActive()) continue;
//
//                 // Ignore rules and early outs (mirror your original checks)
//                 if (predA.collider->GetCollisionResponse() == Collider::CollisionResponse::Ignore ||
//                     predB.collider->GetCollisionResponse() == Collider::CollisionResponse::Ignore)
//                     continue;
//
//                 if (predA.collider->IsIgnoringAllDynamicColliders() || predB.collider->IsIgnoringAllDynamicColliders())
//                     continue;
//
//                 if (predA.collider->IsIgnoringCollider(predB.collider) || predB.collider->IsIgnoringCollider(predA.collider))
//                     continue;
//
//                 auto pair = makePair(aCol, bCol);
//                 if (!testedPairs.insert(pair).second)
//                     continue; // already processed this pair this frame
//                 
//                 if (!AABBOverlap(predA.AABB, predB.AABB))
//                     continue;
//
//                 // Narrow-phase dynamic-dynamic
//                 const auto [Overlap, Hit] = HandleDynamicCollisions(predA, predB);
//
//                 if (Overlap)
//                     m_ActiveTriggers.push_back({ .trigger = predA.collider, .other = predB.collider, .hitInfo = predA.collisionInfoVec.back() });
//
//                 if (Hit)
//                 {
//                     if (predA.collider->IsGenerateHitEvents())
//                         m_HitEventTriggers.push_back({ .trigger = predA.collider, .other = predB.collider, .hitInfo = predA.collisionInfoVec.back() });
//
//                     if (predB.collider->IsGenerateHitEvents())
//                         m_HitEventTriggers.push_back({ .trigger = predB.collider, .other = predA.collider, .hitInfo = predB.collisionInfoVec.back() });
//                 }
//             }
//         }
//
//         // --- dynamic-static ---
//         const size_t statCount = statics.size();
//         for (size_t i = 0; i < dynCount; ++i)
//         {
//             const Collider* dCol = dynamic[i];
//             const auto itPred = predictionIndex.find(dCol);
//             if (itPred == predictionIndex.end()) continue;
//             Prediction& pred = predictionsVec[itPred->second];
//             if (!pred.collider->IsActive()) continue;
//
//             // early-out: dynamic collider ignoring static response
//             if (pred.collider->GetCollisionResponse() == Collider::CollisionResponse::Ignore) continue;
//
//             for (size_t s = 0; s < statCount; ++s)
//             {
//                 const auto sCol = statics[s];
//                 if (!sCol.collider || !sCol.collider->IsActive()) continue;
//
//                 if (pred.collider->IsIgnoringCollider(sCol.collider) || sCol.collider->IsIgnoringCollider(pred.collider)) continue;
//
//                 auto pair = makePair(dCol, sCol.collider);
//                 if (!testedPairs.insert(pair).second)
//                     continue;
//                 
//                 if (!AABBOverlap(pred.AABB, sCol.aabb)) continue;
//
//                 // Narrow-phase dynamic-static
//                 const auto [Overlap, Hit] = HandleStaticCollisions(pred, sCol.collider);
//
//                 if (Overlap)
//                     m_ActiveTriggers.push_back({ .trigger = pred.collider, .other = sCol.collider, .hitInfo = pred.collisionInfoVec.back() });
//
//                 if (Hit && pred.collider->IsGenerateHitEvents())
//                     m_HitEventTriggers.push_back({ .trigger = pred.collider, .other = sCol.collider, .hitInfo = pred.collisionInfoVec.back() });
//             }
//         }
//     }
// }

sf::Vector2f diji::PhysicsWorld::ResolveCollision(Prediction& prediction, const CollisionInfo& collision)
{
    const float velocityAlongNormal = Helpers::DotProduct(prediction.vel, collision.normal);

    // Objects separating? No collision response needed (technically not needed as I'm snapping instead of resolving over dt)
    if (velocityAlongNormal > 0.0f)
        return sf::Vector2f{ 0.0f, 0.0f };

    const float restitution = prediction.collider->GetRestitution();
    const float impulseScalar = -(1.0f + restitution) * velocityAlongNormal;
    const sf::Vector2f impulse = impulseScalar * collision.normal;
    prediction.vel += impulse;
    collision.normalImpulse = impulseScalar;

    constexpr float correctionSlop = 0.1f;    // Minimum penetration to correct
    if (collision.penetration > correctionSlop)
    {
        constexpr float correctionPercent = 0.8f;

        return (collision.penetration - correctionSlop) * correctionPercent * collision.normal;
    }

    // Instead, just set position to the collision boundary
    // prediction.pos = collision.point;
    return sf::Vector2f{ 0.0f, 0.0f };
}

// AI attempt at implementing Coulomb friction model with static and kinetic friction. I haven't checked thus I'm not using it
void diji::PhysicsWorld::ApplyFrictionOnceWithStaticKinetic(Prediction& prediction) const
{
    const float dt = m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    const float mass = prediction.collider->GetMass();
    if (mass <= 0.0f) return;

    // 1) Gather total normal impulse (impulse units: mass * deltaV)
    float totalNormalImpulse = 0.0f;
    sf::Vector2f weightedTangent{0.0f, 0.0f};

    bool anyCollision = false;
    for (const auto& collisionInfo : prediction.collisionInfoVec)
    {
        if (collisionInfo.hasCollision == false) continue;
        anyCollision = true;
        const float absN = std::abs(collisionInfo.normalImpulse);
        totalNormalImpulse += absN;
        weightedTangent += collisionInfo.tangent * absN; 
    }

    if (anyCollision == false) return;

    // If total normal impulse is essentially zero, fallback to simple frame-based budget
    // (This happens if ResolveCollision didn't set impulses for some reason)
    constexpr float eps = std::numeric_limits<float>::epsilon();
    if (totalNormalImpulse < eps)
    {
        // fallback: use force-based friction budget = mu * normalForce * dt
        const float gravityMag = std::abs(m_Gravity.y);
        const float normalForce = mass * gravityMag;
        const float muFallback = prediction.collider->GetKineticFriction();
        const float maxFrictionImpulseFallback = muFallback * normalForce * dt; // impulse units

        // Cancel velocity magnitude up to that budget (opposite direction of velocity)
        const float speed = Helpers::LengthFast(prediction.vel);
        if (speed <= 1e-6f) return;
        const sf::Vector2f velDir = prediction.vel / speed;
        const float neededImpulse = mass * speed; // impulse to stop
        const float appliedImpulse = std::min(maxFrictionImpulseFallback, neededImpulse);
        const sf::Vector2f deltaV = -(appliedImpulse / mass) * velDir;
        prediction.vel += deltaV;
        return;
    }

    // 2) Determine representative tangent direction
    const float tLen = Helpers::LengthFast(weightedTangent);
    sf::Vector2f repTangent;
    if (tLen > eps)
    {
        repTangent = weightedTangent / tLen; // normalized
    }
    else
    {
        // As fallback use current velocity's direction orthogonal to normal sum.
        const float speed = Helpers::LengthFast(prediction.vel);
        if (speed <= 1e-6f) return; // not moving tangentially
        // Direction opposite to velocity (we'll compute tangential later)
        repTangent = prediction.vel / speed;
    }

    // 3) Compute tangential velocity along representative tangent
    const float tangentialVelocity = Helpers::DotProduct(prediction.vel, repTangent);
    // small threshold: no significant tangential motion
    if (std::abs(tangentialVelocity) < 1e-5f) return;

    // 4) Friction budget (impulse) via Coulomb: maxFrictionImpulse = mu * totalNormalImpulse
    // Support both static and kinetic friction coefficients:
    // If your Collider only has one friction value, treat it as kinetic and compute static=1.5*mu_kinetic for a bit "stickiness".
    const float mu_k = prediction.collider->GetKineticFriction();       // kinetic
    float mu_s = prediction.collider->GetStaticFriction(); // static; ensure you add this accessor or fallback below

    // Fallback if collider doesn't expose static friction separately:
    if (mu_s <= 0.0f)
        mu_s = std::max(mu_k * 1.5f, mu_k); // a reasonable default (static >= kinetic)

    const float maxStaticImpulse = mu_s * totalNormalImpulse;
    const float maxKineticImpulse = mu_k * totalNormalImpulse;

    // 5) Determine needed impulse to stop tangential motion immediately:
    const float neededImpulse = std::abs(tangentialVelocity) * mass; // impulse = m * |v_t|

    float appliedImpulse;
    if (neededImpulse <= maxStaticImpulse)
    {
        // We can stop the tangential motion completely (static friction case)
        appliedImpulse = neededImpulse;
    }
    else
    {
        // Sliding (kinetic friction): apply kinetic friction impulse (opposes motion)
        appliedImpulse = maxKineticImpulse;
    }

    if (appliedImpulse <= 0.0f) return;

    // 6) Apply impulse opposite to tangential velocity:
    const float sign = (tangentialVelocity > 0.0f) ? -1.0f : 1.0f;
    const float deltaV = (appliedImpulse / mass) * sign;
    prediction.vel += repTangent * deltaV;
}

void diji::PhysicsWorld::ApplyFrictionOnce(Prediction& prediction) const
{
    const float mu = prediction.collider->GetStaticFriction();
    if (mu <= 0.0f) return;

    const float dt = m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    const float mass = prediction.collider->GetMass();
    if (mass <= 0.0f) return;

    bool hadCollision = false;
    bool hasGroundCollision = false;

    for (const auto& collisionInfo : prediction.collisionInfoVec)
    {
        if (collisionInfo.hasCollision == false)
            continue;

        hadCollision = true;

        // Determine if this is a "ground" collision, assumes normal points upward
        if (collisionInfo.normal.y < -0.5f) // adjust threshold as needed
        {
            hasGroundCollision = true;
            break;
        }
    }

    if (hadCollision == false)
        return;

    if (prediction.collider->IsOnlyApplyingGroundFriction() && hasGroundCollision == false)
        return;

    const float speed = Helpers::LengthFast(prediction.vel);
    if (speed <= Helpers::EPSILON)
        return;

    const float gravityMagnitude = std::abs(m_Gravity.y);
    const float normalForce = mass * gravityMagnitude;
    const float frictionForce = mu * normalForce;
    const float maxFrictionImpulseThisFrame = frictionForce * dt;
    const float neededImpulse = mass * speed;
    const float appliedImpulse = std::min(maxFrictionImpulseThisFrame, neededImpulse);

    if (appliedImpulse <= 0.0f)
        return;

    const sf::Vector2f velDir = prediction.vel / speed;
    const sf::Vector2f deltaV = -(appliedImpulse / mass) * velDir;

    prediction.vel += deltaV;
}

void diji::PhysicsWorld::ApplyFriction(Prediction& prediction)
{
    // We treat normals with y < -threshold as ground contacts.
    constexpr float groundNormalThreshold = 0.7f; // cos ~ 45 degrees -> consider as ground
    const float mass = prediction.collider->GetMass();
    if (mass <= 0.0f) return;

    float totalNormalImpulse = 0.0f;
    sf::Vector2f avgTangent{0.0f, 0.0f};
    int groundContactCount = 0;

    for (const auto& collisionInfo : prediction.collisionInfoVec)
    {
        if (collisionInfo.hasCollision == false) continue;

        if (collisionInfo.normal.y < -groundNormalThreshold)
        {
            totalNormalImpulse += std::abs(collisionInfo.normalImpulse);
            avgTangent += collisionInfo.tangent;
            ++groundContactCount;
        }
    }

    if (groundContactCount == 0) return;

    avgTangent /= static_cast<float>(groundContactCount);
    const float tangentLen = Helpers::LengthFast(avgTangent);
    if (tangentLen <= std::numeric_limits<float>::epsilon()) return;
    avgTangent /= tangentLen;

    const float tangentialVelocity = Helpers::DotProduct(prediction.vel, avgTangent);
    if (std::abs(tangentialVelocity) < Helpers::EPSILON) return;

    // Coulomb friction: maximum friction impulse = mu * totalNormalImpulse
    const float mu = prediction.collider->GetStaticFriction();
    const float maxFrictionImpulse = mu * totalNormalImpulse;
    const float neededImpulse = std::abs(tangentialVelocity) * mass;
    const float appliedImpulse = std::min(maxFrictionImpulse, neededImpulse);
    const float sign = (tangentialVelocity > 0.0f) ? -1.0f : 1.0f;
    const float deltaV = (appliedImpulse / mass) * sign;
    prediction.vel += avgTangent * deltaV;
}

void diji::PhysicsWorld::ApplyFriction(Prediction& prediction, const CollisionInfo& collision) const
{
    // if (collision.normalImpulse <= 0) return;
    
    const float tangentialVelocity = Helpers::DotProduct(prediction.vel, collision.tangent);
    if (std::abs(tangentialVelocity) < 0.001f) return;

    const float mass = prediction.collider->GetMass();
    
    // // Calculate friction coefficients
    // constexpr float staticFriction = 0.7f;   // Prevents sliding from starting
    // // Calculate maximum friction force (Coulomb friction model)
    // const float maxFrictionForce = staticFriction * collision.normalImpulse;
    // // Calculate required force to stop sliding completely
    // const float stoppingForce = std::abs(tangentialVelocity) * m_Mass / m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    // sf::Vector2f frictionForce;
    // if (stoppingForce <= maxFrictionForce)
    // {
    //     // Static friction: stop sliding completely
    //     frictionForce = -tangentialVelocity * collision.tangent * m_Mass / m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    // }
    // else
    // {
    //     constexpr float kineticFriction = 0.5f;
    //     // Kinetic friction: reduce sliding velocity
    //     const float kineticFrictionForce = kineticFriction * collision.normalImpulse;
    //     frictionForce = -std::copysign(kineticFrictionForce, tangentialVelocity) * collision.tangent;
    // }


    // Use normal force (mass * gravity) for friction
    const float gravityMagnitude = std::abs(m_Gravity.y);
    const float normalForce = mass * gravityMagnitude;
    
    const float kineticFriction = prediction.collider->GetStaticFriction();
    const float frictionMagnitude = kineticFriction * normalForce;
    sf::Vector2f frictionForce = -std::copysign(frictionMagnitude, tangentialVelocity) * collision.tangent;
    
    // Clamp friction so it doesn't reverse velocity
    const float maxFriction = std::abs(tangentialVelocity * mass / m_TimeSingletonInstance.GetFixedUpdateDeltaTime());
    if (frictionMagnitude > maxFriction)
        frictionForce = -tangentialVelocity * collision.tangent * mass / m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
    
    // Apply friction to velocity (F = ma, so a = F/m, v += a*dt)
    prediction.vel += (frictionForce / mass) * m_TimeSingletonInstance.GetFixedUpdateDeltaTime();
}

void diji::PhysicsWorld::UpdateFinalPosition(const Prediction& prediction)
{
    prediction.collider->SetVelocity(prediction.vel);
    prediction.collider->GetParent()->SetObjectPosition(prediction.pos);
    prediction.collider->ClearNetForce();
}

diji::PhysicsWorld::CollisionDetectionResult diji::PhysicsWorld::HandleStaticCollisions(Prediction& dynamicCollider, const Collider* staticCollider)
{
    static CollisionDispatcher dispatcher;
    Prediction emptyStaticPrediction;
    return dispatcher.Dispatch(dynamicCollider, emptyStaticPrediction,dynamicCollider.collider, staticCollider);
}

diji::PhysicsWorld::CollisionDetectionResult diji::PhysicsWorld::HandleDynamicCollisions(Prediction& dynamicColliderA, Prediction& dynamicColliderB)
{
    static CollisionDispatcher dispatcher;
    return dispatcher.Dispatch(dynamicColliderA, dynamicColliderB, dynamicColliderA.collider, dynamicColliderB.collider);
}
