#include "TimerManager.h"

#include "TimeSingleton.h"
#include "../Components/Component.h"

#include <ranges>

void diji::TimerManager::Init()
{
    m_TimeSingleton = &TimeSingleton::GetInstance();
}

void diji::TimerManager::Update()
{
    m_IsUpdating = true;
    for (const auto& [handle, timer] : m_Timers)
    {
        if (m_ClearedTimers.contains(handle))
            continue;

        if (timer->TryUpdate(m_TimeSingleton->GetDeltaTime()))
            m_ClearedTimers.insert(handle);
    }
    m_IsUpdating = false;

    for (const TimerHandle handle : m_ClearedTimers)
        m_Timers.erase(handle);
    m_ClearedTimers.clear();

    for (auto& [handle, timer] : m_PendingTimers)
        m_Timers.emplace(handle, std::move(timer));
    m_PendingTimers.clear();
}

// todo: In theory this can cause an issue if the NextTickCallback is made during the frame the object is destroyed
void diji::TimerManager::UpdateNextTickCallbacks()
{
    if (m_NextTickCallbacksVec.empty() && m_PendingNextTickCallbacksVec.empty())
        return;
    
    for (auto& callback : m_NextTickCallbacksVec)
    {
        callback();
    }
    m_NextTickCallbacksVec.clear();

    m_NextTickCallbacksVec.swap(m_PendingNextTickCallbacksVec);
}

diji::TimerManager::TimerHandle diji::TimerManager::SetTimer(const Component* owner, std::function<void()> callback, const float interval, const bool isLooping, const float initialDelay)
{
    const size_t id = ++m_NextId;
    const float timeRemaining = initialDelay + interval >= 0.f ? initialDelay + interval : 0.f;
    auto& timers = m_IsUpdating ? m_PendingTimers : m_Timers;
    timers.emplace(id, std::make_unique<Timer>(id, owner, std::move(callback), timeRemaining, interval, isLooping));

    return id;
}

void diji::TimerManager::ClearTimer(const TimerHandle& handle)
{
    m_PendingTimers.erase(handle);

    if (m_IsUpdating)
    {
        if (m_Timers.contains(handle))
            m_ClearedTimers.insert(handle);
        return;
    }

    m_Timers.erase(handle);
}

void diji::TimerManager::ClearAllTimers()
{
    m_PendingTimers = std::unordered_map<TimerHandle, std::unique_ptr<Timer>>();
    if (m_IsUpdating)
    {
        for (const auto& handle : m_Timers | std::views::keys)
            m_ClearedTimers.insert(handle);
    }
    else
    {
        m_Timers = std::unordered_map<TimerHandle, std::unique_ptr<Timer>>();
    }
    m_NextTickCallbacksVec = std::vector<std::function<void()>>();
    m_PendingNextTickCallbacksVec = std::vector<std::function<void()>>();
}

void diji::TimerManager::DelayUntilNextTick(std::function<void()> callback)
{
    m_PendingNextTickCallbacksVec.emplace_back(std::move(callback));
}
