#pragma once
#include "Engine/Components/Component.h"
#include "Engine/Singleton/TimerManager.h"
#include "../../../Singletons/GameData.h"

#include <limits>
#include <string>
#include <vector>
#include <SFML/System/Vector2.hpp>

namespace superMarioBros
{
    class PlayerCharacter;

    class CastleEnding final : public diji::Component
    {
    public:
        explicit CastleEnding(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~CastleEnding() noexcept override = default;

        void Init() override {}
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void Trigger(PlayerCharacter* playerCharacter);
        void SetBowserDefeated() { m_IsBowserDefeated = true; }

    private:
        const CastleEndingData& m_CastleEndingData = GameData::GetInstance().GetCastleEndingData();
        PlayerCharacter* m_PlayerCharacterCompPtr = nullptr;
        std::vector<const diji::GameObject*> m_BridgePieces;
        size_t m_NextBridgePieceIndex = 0;
        diji::TimerManager::TimerHandle m_CollapseTimerHandle{ std::numeric_limits<std::size_t>::max() };
        sf::Vector2f m_ToadPosition{};
        bool m_IsTriggered = false;
        bool m_IsBowserDefeated = false;
        bool m_IsPrincessEnding = false;

        void CollectBridgePieces();
        void CollapseNextBridgePiece();
        void WalkToToad();
        void ShowEndText() const;
        void SpawnEndText(const std::string& text, const sf::Vector2f& offset) const;
        static void FinishLevel();
    };
}
