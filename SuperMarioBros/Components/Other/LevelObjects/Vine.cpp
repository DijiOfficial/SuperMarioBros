#include "Vine.h"

#include "Engine/Collision/Collider.h"
#include "Engine/Components/Camera.h"
#include "Engine/Components/SpriteRenderComp.h"
#include "Engine/Components/Transform.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Interfaces/ISoundSystem.h"
#include "Engine/Singleton/SceneManager.h"
#include "Engine/Singleton/TimeSingleton.h"

#include <algorithm>
#include <cmath>
#include <memory>

void superMarioBros::Vine::Init()
{
    m_TransformCompPtr = GetOwner()->GetRootComponent();
    m_ColliderCompPtr = GetOwner()->GetComponent<diji::Collider>();
}

void superMarioBros::Vine::FixedUpdate()
{
    if (m_Height >= m_MaxHeight) return;

    m_Height = std::min(m_Height + m_VineData.growSpeed * diji::TimeSingleton::GetInstance().GetFixedUpdateDeltaTime(), m_MaxHeight);

    const float height = std::max(m_Height, 1.0f);
    m_ColliderCompPtr->ResizeCollider(sf::Vector2f{ m_VineData.colliderWidth, height });
    m_ColliderCompPtr->SetColliderOffset(sf::Vector2f{ 0.0f, -height * 0.5f });
    m_ColliderCompPtr->SyncTransform();

    UpdateVisuals();
}

void superMarioBros::Vine::SpawnVine(const diji::GameObject* world, const sf::Vector2f& bottomCenter)
{
    const VineData& vineData = GameData::GetInstance().GetVineData();
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const auto& sceneManager = diji::SceneManager::GetInstance();

    const sf::View& view = sceneManager.GetMainCamera()->GetComponent<diji::Camera>()->GetCameraView();
    const float screenTop = view.getCenter().y - view.getSize().y * 0.5f;
    const float maxHeight = std::max(bottomCenter.y - screenTop, tileSize);

    diji::ServiceLocator::GetSoundSystem().AddSoundRequest(vineData.growSound, false);

    auto vine = std::make_unique<diji::GameObject>();
    vine->SetObjectPosition(bottomCenter);
    vine->AddComponent<diji::Collider>(diji::CollisionShape::ShapeType::RECT, sf::Vector2f{ vineData.colliderWidth, 1.0f });
    auto* vineComp = vine->AddComponent<Vine>(maxHeight);

    const auto collider = vine->GetComponent<diji::Collider>();
    collider->SetCollisionResponse(diji::Collider::CollisionResponse::Overlap);
    collider->SetAffectedByGravity(false);
    collider->SetIsMoveable(false);
    collider->SetCanSleep(false);
    collider->SetTag("vine");

    const diji::GameObject* vineObject = sceneManager.SpawnGameObject("vine", std::move(vine), bottomCenter);
    if (world != nullptr)
        vineObject->AttachToObject(world, true);

    const int stemCount = static_cast<int>(std::ceil(maxHeight / tileSize));
    for (int index = 0; index < stemCount; ++index)
    {
        const sf::Vector2f stemPosition{ bottomCenter.x, bottomCenter.y - (static_cast<float>(index) + 0.5f) * tileSize };
        auto stem = std::make_unique<diji::GameObject>();
        stem->SetObjectPosition(stemPosition);
        auto* stemSprite = stem->AddComponent<diji::SpriteRenderComponent>(vineData.texture, vineData.frameSize, 1, 0.0f);
        stemSprite->SetStartingFrameX(1);
        stemSprite->UpdateFrame();
        stemSprite->DisableRender();
        stem->SetRenderLayer(vineData.renderLayer);

        const diji::GameObject* stemObject = sceneManager.SpawnGameObject("vineStem", std::move(stem), stemPosition);
        stemObject->AttachToObject(vineObject, true);
        vineComp->AddStem(stemObject->GetComponent<diji::SpriteRenderComponent>());
    }

    auto topPiece = std::make_unique<diji::GameObject>();
    topPiece->SetObjectPosition(bottomCenter);
    auto* topSprite = topPiece->AddComponent<diji::SpriteRenderComponent>(vineData.texture, vineData.frameSize, 1, 0.0f);
    topSprite->SetStartingFrameX(0);
    topSprite->UpdateFrame();
    topPiece->SetRenderLayer(vineData.renderLayer);

    diji::GameObject* topPieceObject = sceneManager.SpawnGameObject("vineTop", std::move(topPiece), bottomCenter);
    topPieceObject->AttachToObject(vineObject, true);
    vineComp->SetTopPiece(topPieceObject);
}

void superMarioBros::Vine::AddStem(diji::SpriteRenderComponent* stemSpriteRenderCompPtr)
{
    m_StemSpriteRenderCompPtrs.push_back(stemSpriteRenderCompPtr);
}

void superMarioBros::Vine::SetTopPiece(const diji::GameObject* topPiece)
{
    m_TopPieceTransformCompPtr = topPiece->GetRootComponent();
    m_TopPieceSpriteRenderCompPtr = topPiece->GetComponent<diji::SpriteRenderComponent>();
    UpdateVisuals();
}

float superMarioBros::Vine::GetTopY() const
{
    return m_TransformCompPtr->GetWorldPosition().y - m_Height;
}

float superMarioBros::Vine::GetX() const
{
    return m_TransformCompPtr->GetWorldPosition().x;
}

void superMarioBros::Vine::UpdateVisuals() const
{
    const float tileSize = GameData::GetInstance().GetWorldData().tileSize;
    const sf::Vector2f bottom = m_TransformCompPtr->GetWorldPosition();

    for (size_t index = 0; index < m_StemSpriteRenderCompPtrs.size(); ++index)
    {
        if (static_cast<float>(index + 1) * tileSize <= m_Height)
            m_StemSpriteRenderCompPtrs[index]->EnableRender();
    }

    if (m_TopPieceTransformCompPtr == nullptr) return;

    m_TopPieceTransformCompPtr->SetWorldPosition(sf::Vector2f{ bottom.x, bottom.y - std::max(m_Height, tileSize * 0.5f) + tileSize * 0.5f });
}
