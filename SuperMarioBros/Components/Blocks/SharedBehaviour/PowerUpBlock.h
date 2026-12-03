#pragma once
#include "../BaseBlock.h"

namespace superMarioBros
{
    class PowerUpBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~PowerUpBlock() noexcept override = default;

        void Init() override;
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreatePowerUpTemplate();
        static void AddPowerUpVisual(diji::GameObject* itemTemplate);
        
    private:
        void CreateItemTemplate() override;
        void OnAnimationEnd() override;
    };
}
