#pragma once
#include "../BaseBlock.h"

namespace superMarioBros
{
    class StarBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~StarBlock() noexcept override = default;

        void Init() override;
        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateStarTemplate();
        
    private:
        void CreateItemTemplate() override;
    };
}
