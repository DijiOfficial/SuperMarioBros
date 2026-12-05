#pragma once
#include "Engine/Components/Component.h"

#include <vector>

namespace superMarioBros
{
    class WaterCurrent final : public diji::Component
    {
    public:
        explicit WaterCurrent(diji::GameObject* ownerPtr, float leftX, float rightX);
        ~WaterCurrent() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override;

        [[nodiscard]] static const WaterCurrent* FindCurrentAt(float x);
        [[nodiscard]] float GetCenterX() const { return (m_LeftX + m_RightX) * 0.5f; }

    private:
        inline static std::vector<const WaterCurrent*> m_ActiveCurrents;
        float m_LeftX;
        float m_RightX;
    };
}
