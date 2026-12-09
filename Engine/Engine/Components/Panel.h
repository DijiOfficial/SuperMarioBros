#pragma once
#include "Render.h"

#include <vector>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RectangleShape.hpp>

namespace diji
{
    struct PanelStyle
    {
        sf::Color fillColor{ 0, 0, 0 };
        sf::Color outlineColor{ 255, 255, 255 };
        float outlineThickness = 0.0f;
        float paddingRatio = 0.0f;
    };

    class Panel final : public Render
    {
    public:
        explicit Panel(GameObject* ownerPtr, const PanelStyle& style);
        ~Panel() noexcept override = default;

        Panel(const Panel& other) = delete;
        Panel(Panel&& other) = delete;
        Panel& operator=(const Panel& other) = delete;
        Panel& operator=(Panel&& other) = delete;

        void Init() override {}
        void RenderFrame() const override;

        void AddTarget(const GameObject* target);
        void RemoveTarget(const GameObject* target);
        void ClearTargets() { m_Targets.clear(); }

    private:
        struct PanelBounds
        {
            float left = 0.0f;
            float top = 0.0f;
            float right = 0.0f;
            float bottom = 0.0f;
            unsigned int largestCharacterSize = 0;
            bool isEmpty = true;
        };

        std::vector<const GameObject*> m_Targets;
        PanelStyle m_Style;
        mutable sf::RectangleShape m_Shape;
        mutable sf::FloatRect m_ShapeRect;

        static void AddVisibleBounds(const GameObject* object, PanelBounds& bounds);
        static void AddRect(const sf::FloatRect& rect, PanelBounds& bounds);
    };
}
