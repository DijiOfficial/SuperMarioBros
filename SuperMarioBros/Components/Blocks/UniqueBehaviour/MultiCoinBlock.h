#pragma once
#include "Engine/Singleton/TimerManager.h"
#include "../BaseBlock.h"
#include "../../../Singletons/GameData.h"

namespace superMarioBros
{
    class MultiCoinBlock final : public BaseBlock
    {
    public:
        using BaseBlock::BaseBlock;
        ~MultiCoinBlock() noexcept override = default;

        void Init() override;
        
    private:
        diji::TimerManager::TimerHandle m_TimerHandle{ std::numeric_limits<std::size_t>::max() };
        int m_CoinsLeft = GameData::GetInstance().GetBlockData().multiCoinCount;
        bool m_IsLastHit = false;
        bool m_CanBeHit = true;

        void OnAnimationStart() override;
        void OnAnimationEnd() override;
    };
}
