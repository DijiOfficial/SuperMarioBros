#pragma once
#include "Engine/Components/Component.h"
#include "../../../Singletons/GameData.h"

#include <string>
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
        explicit Vine(diji::GameObject* ownerPtr, const float maxHeight, std::string warpTargetMap) : Component{ ownerPtr }, m_WarpTargetMap{ std::move(warpTargetMap) }, m_MaxHeight{ maxHeight } {}
        ~Vine() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}

        void Update() override {}
        void FixedUpdate() override;
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        static Vine* SpawnVine(const diji::GameObject* world, const sf::Vector2f& bottomCenter, const std::string& warpTargetMap = {}, float fixedHeight = 0.0f);

        void AddStem(diji::SpriteRenderComponent* stemSpriteRenderCompPtr);
        void SetTopPiece(const diji::GameObject* topPiece);
        [[nodiscard]] float GetTopY() const;
        [[nodiscard]] float GetX() const;
        [[nodiscard]] bool IsFullyGrown() const { return m_Height >= m_MaxHeight; }
        [[nodiscard]] const std::string& GetWarpTargetMap() const { return m_WarpTargetMap; }

    private:
        const VineData& m_VineData = GameData::GetInstance().GetVineData();
        diji::Collider* m_ColliderCompPtr = nullptr;
        diji::Transform* m_TransformCompPtr = nullptr;
        diji::Transform* m_TopPieceTransformCompPtr = nullptr;
        diji::SpriteRenderComponent* m_TopPieceSpriteRenderCompPtr = nullptr;
        std::vector<diji::SpriteRenderComponent*> m_StemSpriteRenderCompPtrs;
        std::string m_WarpTargetMap;
        float m_MaxHeight = 0.0f;
        float m_Height = 0.0f;

        void ApplyHeight() const;
        void UpdateVisuals() const;
    };
}
