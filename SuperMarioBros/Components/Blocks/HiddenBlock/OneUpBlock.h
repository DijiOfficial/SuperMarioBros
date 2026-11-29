#pragma once
#include "HiddenBlock.h"

namespace superMarioBros
{
    class OneUpBlock final : public HiddenBlock
    {
    public:
        using HiddenBlock::HiddenBlock;
        ~OneUpBlock() noexcept override = default;

        void Init() override;
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateOneUpMushroomTemplate();
        
    private:
        void CreateItemTemplate() override;
    };
}
