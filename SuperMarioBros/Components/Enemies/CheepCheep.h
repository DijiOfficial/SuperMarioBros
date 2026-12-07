#pragma once
#include "SwimmingEnemy.h"
#include "Engine/Interfaces/EventSystem.h"

namespace superMarioBros
{
    class CheepCheep final : public SwimmingEnemy
    {
    public:
        explicit CheepCheep(diji::GameObject* ownerPtr, bool isRed);
        ~CheepCheep() noexcept override = default;

        void Start() override;
        void OnDestroy() override;

        diji::Event<> OnDestroyedEvent;

    protected:
        void Swim(float deltaTime) override;

    private:
        const CheepCheepData& m_CheepCheepData = GameData::GetInstance().GetCheepCheepData();
        float m_SpawnY = 0.0f;
        float m_VerticalDirection = -1.0f;
    };
}
