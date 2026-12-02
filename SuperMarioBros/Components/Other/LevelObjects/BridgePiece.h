#pragma once
#include "Engine/Components/Component.h"

namespace superMarioBros
{
    // NOTE: This class is used as a marker for bridge pieces in the CastleEnding component. It does not have any functionality on its own.
    class BridgePiece final : public diji::Component
    {
    public:
        explicit BridgePiece(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~BridgePiece() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}
    };
}
