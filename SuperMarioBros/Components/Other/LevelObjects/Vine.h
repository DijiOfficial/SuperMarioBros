#pragma once
#include "Engine/Components/Component.h"
#include "../../../Singletons/GameData.h"

#include <vector>
#include <SFML/System/Vector2.hpp>

namespace diji
{
    class Collider;
    class SpriteRenderComponent;
    class Transform;
}

namespace superMarioBros
{
    class Vine final : public diji::Component
    {
    public:
        explicit Vine(diji::GameObject* ownerPtr, const float maxHeight) : Component{ ownerPtr }, m_MaxHeight{ maxHeight } {}
        ~Vine() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        static void SpawnVine(const diji::GameObject* world, const sf::Vector2f& bottomCenter);

        void AddStem(diji::SpriteRenderComponent* stemSpriteRenderCompPtr);
        void SetTopPiece(const diji::GameObject* topPiece);
        [[nodiscard]] float GetTopY() const;
        [[nodiscard]] float GetX() const;

    private:
        const VineData& m_VineData = GameData::GetInstance().GetVineData();
        diji::Collider* m_ColliderCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::Transform* m_TopPieceTransformCompPtr = nullptr;
        diji::SpriteRenderComponent* m_TopPieceSpriteRenderCompPtr = nullptr;
        std::vector<diji::SpriteRenderComponent*> m_StemSpriteRenderCompPtrs;
        float m_MaxHeight = 0.0f;
        float m_Height = 0.0f;

        void UpdateVisuals() const;
    };
}
