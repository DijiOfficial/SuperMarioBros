#pragma once
#include "../BaseBlock.h"

#include <string>

namespace superMarioBros
{
    class BreakableBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~BreakableBlock() noexcept override = default;

        void Init() override;

        void SetDebrisTexture(const std::string& debrisTexturePath) { m_DebrisTexturePath = debrisTexturePath; }

    private:
        std::string m_DebrisTexturePath = "graphics/blockDebris.png";

        void OnAnimationStart() override;
    };
}
