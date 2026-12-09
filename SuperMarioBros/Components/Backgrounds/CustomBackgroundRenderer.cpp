#include "CustomBackgroundRenderer.h"

#include "Engine/Components/Camera.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Core/Renderer.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../Singletons/GameData.h"

#include <cmath>

void superMarioBros::CustomBackgroundRenderer::Init()
{
    const float scale = GameData::GetInstance().GetWorldData().nesPixelSize;
    m_OwnerPtr = GetOwner();
    m_OwnerPtr->SetObjectScale2D(sf::Vector2f{ scale, scale });

    m_TextureCompPtr = m_OwnerPtr->GetComponent<diji::TextureComp>();
    m_TextureCompPtr->SetOriginToCenter();
    m_TransformCompPtr = m_OwnerPtr->GetRootComponent();

    m_TextureHandle = m_TextureCompPtr->GetTexture();
    m_Width = static_cast<float>(m_TextureHandle.GetSize().x) * scale;
    m_WidthCenter = m_Width * 0.5f;
    m_Height = static_cast<float>(m_TextureHandle.GetSize().y) * scale;
}

void superMarioBros::CustomBackgroundRenderer::SetBackgroundTexture(const std::string& filename)
{
    m_TextureCompPtr->SetTexture(filename);
    m_TextureCompPtr->SetOriginToCenter();

    m_TextureHandle = m_TextureCompPtr->GetTexture();
    m_Width = static_cast<float>(m_TextureHandle.GetSize().x) * m_OwnerPtr->GetObjectScale2D().x;
    m_WidthCenter = m_Width * 0.5f;
    m_Height = static_cast<float>(m_TextureHandle.GetSize().y) * m_OwnerPtr->GetObjectScale2D().y;
}

void superMarioBros::CustomBackgroundRenderer::RenderFrame() const
{
    if (m_Render == false || m_TextureHandle.IsValid() == false)
        return;

    // not very efficient but works for now
    const WorldData& worldData = GameData::GetInstance().GetWorldData();
    const float bottomY = static_cast<float>(worldData.backgroundBottomRow) * worldData.tileSize;
    const float posY = bottomY - m_Height * 0.5f + m_VerticalOffset;
    const float cameraCenterX = diji::SceneManager::GetInstance().GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView().getCenter().x;
    const int chunk = static_cast<int>(std::floor((cameraCenterX - m_WidthCenter) / m_Width));

    const float posX = m_Width * chunk + m_WidthCenter;
    const float posX2 = m_Width * (chunk + 1) + m_WidthCenter;
    const sf::Vector2f& scale = m_OwnerPtr->GetObjectScale2D();
    // Render center tile
    diji::Renderer::GetInstance().RenderTexture(
        m_TextureHandle.Get(),
        m_TextureCompPtr->GetOrigin(),
        m_OwnerPtr->GetObjectRotation(),
        posX, posY,
        scale.x,
        scale.y);
    
    diji::Renderer::GetInstance().RenderTexture(
        m_TextureHandle.Get(),
        m_TextureCompPtr->GetOrigin(),
        m_OwnerPtr->GetObjectRotation(),
        posX2, posY,
        scale.x,
        scale.y);

}
