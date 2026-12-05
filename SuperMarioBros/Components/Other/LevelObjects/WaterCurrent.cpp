#include "WaterCurrent.h"

#include <algorithm>

superMarioBros::WaterCurrent::WaterCurrent(diji::GameObject* ownerPtr, const float leftX, const float rightX)
    : Component{ ownerPtr }
    , m_LeftX{ leftX }
    , m_RightX{ rightX }
{
}

void superMarioBros::WaterCurrent::Init()
{
    m_ActiveCurrents.push_back(this);
}

void superMarioBros::WaterCurrent::OnDestroy()
{
    std::erase(m_ActiveCurrents, this);
}

const superMarioBros::WaterCurrent* superMarioBros::WaterCurrent::FindCurrentAt(const float x)
{
    const auto it = std::ranges::find_if(m_ActiveCurrents, [x](const WaterCurrent* current)
    {
        return x >= current->m_LeftX && x <= current->m_RightX;
    });
    return it != m_ActiveCurrents.end() ? *it : nullptr;
}
