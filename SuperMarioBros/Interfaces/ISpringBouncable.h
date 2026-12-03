#pragma once
#include "Engine/Interfaces/IInterface.h"

namespace diji
{
    class Collider;
}

namespace superMarioBros
{
    class ISpringBouncable : public diji::IInterface
    {
    public:
        ~ISpringBouncable() noexcept override = default;

        virtual void OnSpringLanded(const diji::Collider* springCollider) = 0;
        virtual void OnSpringMoved(float offsetY, bool isSuperJumpWindow) = 0;
        virtual void LaunchFromSpring(float normalSpeed, float superSpeed) = 0;
    };
}
