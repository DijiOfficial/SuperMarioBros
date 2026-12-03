#pragma once
#include "../BaseBlock.h"

namespace superMarioBros
{
    class VineBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~VineBlock() noexcept override = default;

    private:
        void OnAnimationEnd() override;
    };
}
