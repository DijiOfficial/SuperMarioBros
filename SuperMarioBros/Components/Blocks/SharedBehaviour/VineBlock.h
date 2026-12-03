#pragma once
#include "../BaseBlock.h"

#include <string>

namespace superMarioBros
{
    class VineBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~VineBlock() noexcept override = default;

        void SetWarpTargetMap(const std::string& warpTargetMap) { m_WarpTargetMap = warpTargetMap; }

    private:
        std::string m_WarpTargetMap;

        void OnAnimationEnd() override;
    };
}
