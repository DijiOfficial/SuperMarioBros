#include "Panel.h"

#include "TextComp.h"
#include "TextureComp.h"
#include "Transform.h"
#include "../Core/GameObject.h"
#include "../Core/Renderer.h"

#include <algorithm>

diji::Panel::Panel(GameObject* ownerPtr, const PanelStyle& style)
    : Render(ownerPtr)
    , m_Style{ style }
{
    m_Shape.setFillColor(m_Style.fillColor);
    m_Shape.setOutlineColor(m_Style.outlineColor);
    m_Shape.setOutlineThickness(m_Style.outlineThickness);
}

void diji::Panel::RenderFrame() const
{
    if (m_Render == false)
        return;

    PanelBounds bounds;
    for (const GameObject* target : m_Targets)
        AddVisibleBounds(target, bounds);

    if (bounds.isEmpty)
        return;

    const float padding = static_cast<float>(bounds.largestCharacterSize) * m_Style.paddingRatio;
    const sf::FloatRect rect{ sf::Vector2f{ bounds.left - padding, bounds.top - padding }, sf::Vector2f{ bounds.right - bounds.left + padding * 2.0f, bounds.bottom - bounds.top + padding * 2.0f } };
    if (rect != m_ShapeRect)
    {
        m_ShapeRect = rect;
        m_Shape.setPosition(rect.position);
        m_Shape.setSize(rect.size);
    }

    Renderer::GetInstance().DrawShape(m_Shape);
}

void diji::Panel::AddTarget(const GameObject* target)
{
    if (target == nullptr || std::ranges::find(m_Targets, target) != m_Targets.end())
        return;

    m_Targets.push_back(target);
}

void diji::Panel::RemoveTarget(const GameObject* target)
{
    std::erase(m_Targets, target);
}

void diji::Panel::AddVisibleBounds(const GameObject* object, PanelBounds& bounds)
{
    if (object->IsActive() == false)
        return;

    const Render* render = object->GetComponent<Render>();
    const bool isRendering = render == nullptr || render->IsRendering();
    const sf::Vector2f position = object->GetObjectPosition();

    if (const auto* textComp = object->GetComponent<TextComp>(); textComp && isRendering)
    {
        const sf::Text& text = textComp->GetText();
        const sf::FloatRect localBounds = text.getLocalBounds();
        if (localBounds.size.x > 0.0f && localBounds.size.y > 0.0f)
        {
            const sf::Vector2f topLeft = textComp->GetIsCentered() ? position - localBounds.size * 0.5f : position - text.getOrigin() + localBounds.position;
            AddRect(sf::FloatRect{ topLeft, localBounds.size }, bounds);
            bounds.largestCharacterSize = std::max(bounds.largestCharacterSize, text.getCharacterSize());
        }
    }
    else if (const auto* textureComp = object->GetComponent<TextureComp>(); textureComp && isRendering)
    {
        const sf::Vector2f scale{ textureComp->GetScaleX(), textureComp->GetScaleY() };
        const sf::Vector2u textureSize = textureComp->GetSize();
        const sf::Vector2f origin = textureComp->GetOrigin();
        const sf::Vector2f topLeft{ position.x - origin.x * scale.x, position.y - origin.y * scale.y };
        AddRect(sf::FloatRect{ topLeft, sf::Vector2f{ static_cast<float>(textureSize.x) * scale.x, static_cast<float>(textureSize.y) * scale.y } }, bounds);
    }

    for (const Transform* child : object->GetRootComponent()->GetChildren())
        AddVisibleBounds(child->GetGameObject(), bounds);
}

void diji::Panel::AddRect(const sf::FloatRect& rect, PanelBounds& bounds)
{
    const float right = rect.position.x + rect.size.x;
    const float bottom = rect.position.y + rect.size.y;
    if (bounds.isEmpty)
    {
        bounds.left = rect.position.x;
        bounds.top = rect.position.y;
        bounds.right = right;
        bounds.bottom = bottom;
        bounds.isEmpty = false;
        return;
    }

    bounds.left = std::min(bounds.left, rect.position.x);
    bounds.top = std::min(bounds.top, rect.position.y);
    bounds.right = std::max(bounds.right, right);
    bounds.bottom = std::max(bounds.bottom, bottom);
}
