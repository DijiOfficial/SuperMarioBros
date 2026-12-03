#pragma once
#include "../BaseBlock.h"

namespace superMarioBros
{
    class HiddenBlock : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~HiddenBlock() noexcept override = default;

        void Init() override;
        void Start() override;

        [[nodiscard]] static std::unique_ptr<diji::GameObject> CreateOneUpMushroomTemplate();
        
    private:
        void OnAnimationStart() override;
        void OnAnimationEnd() override;
        void CreateItemTemplate() override;
    };
}
