#include "AutoDestroy.h"

#include "../Core/GameObject.h"
#include "../Singleton/SceneManager.h"
#include "../Singleton/TimerManager.h"

void diji::AutoDestroy::Init()
{
    (void)TimerManager::GetInstance().SetTimer(this, [&]
    {
        GetOwner()->Destroy();
    }, m_LifeTime, false);
}
