#pragma once
#include "../BaseBlock.h"

namespace superMarioBros
{
    class OneUpBrick final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~OneUpBrick() noexcept override = default;

        void Init() override;

    private:
        void CreateItemTemplate() override;
    };
}
