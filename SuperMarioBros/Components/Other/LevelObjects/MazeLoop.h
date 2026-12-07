#pragma once
#include "Engine/Components/Component.h"
#include "../../../Helpers/LevelData.h"

namespace diji
{
    class Camera;
    class Collider;
}

namespace superMarioBros
{
    class PlayerInputManager;

    class MazeLoop final : public diji::Component
    {
    public:
        explicit MazeLoop(diji::GameObject* ownerPtr, const MazeLoopInfo& mazeLoopInfo, int layoutColumn);
        ~MazeLoop() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override;

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

    private:
        MazeLoopInfo m_MazeLoopInfo;
        int m_LayoutColumn = 0;
        const diji::Camera* m_CameraCompPtr = nullptr;
        const diji::Collider* m_PlayerColliderCompPtr = nullptr;
        const PlayerInputManager* m_PlayerInputManagerCompPtr = nullptr;
        float m_LastCameraRight = 0.0f;
        int m_LastGroundedRow = -1;

        [[nodiscard]] float GetCameraRight() const;
        [[nodiscard]] int GetPlayerStandingRow() const;
        [[nodiscard]] bool HasPlayerPassed() const;
    };
}
