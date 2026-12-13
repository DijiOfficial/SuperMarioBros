#include "Scene.h"

#include "Engine.h"
#include "Renderer.h"
#include "../Collision/Collider.h"
#include "../Components/Camera.h"

#include <algorithm>
#include <charconv>
#include <format>
#include <ranges>
#include <stdexcept>

namespace
{
    std::vector<diji::GameObject*> GetInCreationOrder(const std::unordered_map<std::string, std::unique_ptr<diji::GameObject>>& objects)
    {
        std::vector<diji::GameObject*> orderedObjects;
        orderedObjects.reserve(objects.size());
        for (const auto& gameObject : objects | std::views::values)
            orderedObjects.push_back(gameObject.get());

        std::ranges::sort(orderedObjects, {}, &diji::GameObject::GetCreationIndex);
        return orderedObjects;
    }
}

diji::Scene::~Scene() noexcept
{
    m_ObjectsUPtrMap.clear();
    m_CanvasObjectsUPtrMap.clear();
}

void diji::Scene::Init()
{
    for (const auto* gameObject : GetInCreationOrder(m_ObjectsUPtrMap))
    {
        gameObject->Init();
    }

    for (const auto* gameObject : GetInCreationOrder(m_CanvasObjectsUPtrMap))
    {
        gameObject->Init();
    }

    if (m_StaticBackgroundObjUPtr)
        m_StaticBackgroundObjUPtr->Init();
}

void diji::Scene::Start()
{
    for (auto* gameObject : GetInCreationOrder(m_ObjectsUPtrMap))
    {
        gameObject->Start();
    }

    for (auto* gameObject : GetInCreationOrder(m_CanvasObjectsUPtrMap))
    {
        gameObject->Start();
    }

    if (m_StaticBackgroundObjUPtr)
        m_StaticBackgroundObjUPtr->Start();

    m_MainCameraCompPtr = m_MainCameraObjPtr ? m_MainCameraObjPtr->GetComponent<Camera>() : nullptr;
    m_MainCameraViewCopy = m_MainCameraCompPtr ? m_MainCameraCompPtr->GetCameraView() : sf::View{};
    m_RenderBackground = m_StaticBackgroundObjUPtr && m_MainCameraCompPtr;
}

void diji::Scene::FixedUpdate()
{
    for (const auto& gameObject : m_ObjectsUPtrMap | std::views::values)
    {
        gameObject->FixedUpdate();
    }

    for (const auto& gameObject : m_CanvasObjectsUPtrMap | std::views::values)
    {
        gameObject->FixedUpdate();
    }
}

void diji::Scene::Update()
{
    for(const auto& gameObject : m_ObjectsUPtrMap | std::views::values)
    {
        gameObject->Update();
    }

    for (const auto& gameObject : m_CanvasObjectsUPtrMap | std::views::values)
    {
        gameObject->Update();
    }
}

void diji::Scene::LateUpdate()
{
    for (const auto& gameObject : m_ObjectsUPtrMap | std::views::values)
    {
        gameObject->LateUpdate();
    }

    for (const auto& gameObject : m_CanvasObjectsUPtrMap | std::views::values)
    {
        gameObject->LateUpdate();
    }

    for (auto& view : m_MultiplayerViews)
    {
        view.Update();
    }
}

void diji::Scene::Render() const
{
    if (m_IsUsingMultiplayerViews)
    {
        RenderMultiplayerViews();
    }
    else
    {
        if (m_RenderBackground)
        {
            Renderer::GetInstance().SetView(m_MainCameraViewCopy);
            m_StaticBackgroundObjUPtr->Render();
        }
        
        if (m_MainCameraCompPtr) // todo: what happens if there is no camera?
            Renderer::GetInstance().SetView(m_MainCameraCompPtr->GetCameraView());
        
        DrawGameObjects();
    }
    
    Renderer::GetInstance().SetView(m_CanvasView);
    for (const auto& gameObjects : m_CanvasRenderMap | std::views::values)
    {
        for (const auto& gameObject : gameObjects)
        {
            gameObject->Render();
        }
    }
}

void diji::Scene::RenderMultiplayerViews() const
{
    for (size_t i = 0; i < m_MultiplayerViews.size(); ++i)
    {
        // Set background view
        if (m_StaticBackgroundObjUPtr)
        {
            Renderer::GetInstance().SetView(m_MultiplayerViewsCopy[i].GetView());
            m_StaticBackgroundObjUPtr->Render();
        }

        // Set gameplay view
        Renderer::GetInstance().SetView(m_MultiplayerViews[i].GetView());
        DrawGameObjects();
    }
}

void diji::Scene::OnDestroy()
{
    // Clear listeners from objects in this scene and free the memory used by the events
    EventRegistry::GetInstance().ClearAllEvents();
    
    for (const auto& gameObject : m_ObjectsUPtrMap | std::views::values)
    {
        gameObject->OnDestroy();
    }

    for (const auto& gameObject : m_CanvasObjectsUPtrMap | std::views::values)
    {
        gameObject->OnDestroy();
    }

    m_ObjectsUPtrMap = std::unordered_map<std::string, std::unique_ptr<GameObject>>();
    m_CanvasObjectsUPtrMap = std::unordered_map<std::string, std::unique_ptr<GameObject>>();
    m_CanvasRenderMap = std::map<int, std::unordered_set<const GameObject*>>();
    m_RenderChunks = std::unordered_map<GameObject::ChunkCoord, RenderChunk, ChunkCoordHasher>();
    m_RenderChunkModifications = std::vector<RenderChunkModification>();
    m_AlwaysRender = std::map<GameObject::RenderLayer, std::unordered_set<const GameObject*>>();
    m_IsDrawCacheDirty = true;
}

diji::GameObject* diji::Scene::CreateCameraObject(const std::string& name)
{
    m_MainCameraObjPtr = CreateGameObject(name);

    return m_MainCameraObjPtr;
}

diji::GameObject* diji::Scene::CreateGameObject(const std::string& name)
{
    if (m_ObjectsUPtrMap.contains(name))
        throw std::runtime_error("A GameObject with the given name already exists.");
	
    m_ObjectsUPtrMap[name] = std::make_unique<GameObject>();
    m_ObjectsUPtrMap[name]->SetName(name);
    return m_ObjectsUPtrMap.at(name).get();
}

diji::GameObject* diji::Scene::CreateGameObject(const std::string& name, const GameObject* original)
{
    if (m_ObjectsUPtrMap.contains(name))
        throw std::runtime_error("A GameObject with the given name already exists.");

    m_ObjectsUPtrMap[name] = std::make_unique<GameObject>();
    original->CreateDuplicate(m_ObjectsUPtrMap.at(name).get());
    m_ObjectsUPtrMap[name]->SetName(name);
    return m_ObjectsUPtrMap.at(name).get();
}

diji::GameObject* diji::Scene::CreateGameObjectFromTemplate(const std::string& name, const GameObject* original)
{
    const std::string finalName = GenerateUniqueName(m_ObjectsUPtrMap, name);

    m_ObjectsUPtrMap[finalName] = std::make_unique<GameObject>();
    original->CreateDuplicate(m_ObjectsUPtrMap[finalName].get());
    m_ObjectsUPtrMap[finalName]->SetName(finalName);

    return m_ObjectsUPtrMap[finalName].get();
}

diji::GameObject* diji::Scene::CreateCanvasObjectFromTemplate(const std::string& name, const GameObject* original)
{
    const std::string finalName = GenerateUniqueName(m_CanvasObjectsUPtrMap, name);

    m_CanvasObjectsUPtrMap[finalName] = std::make_unique<GameObject>();
    original->CreateDuplicate(m_CanvasObjectsUPtrMap[finalName].get());
    m_CanvasObjectsUPtrMap[finalName]->SetName(finalName);
    m_CanvasRenderMap[m_CanvasObjectsUPtrMap[finalName]->GetRenderLayer()].insert(m_CanvasObjectsUPtrMap[finalName].get());
    return m_CanvasObjectsUPtrMap[finalName].get();
}

diji::GameObject* diji::Scene::AddObjectToScene(std::unique_ptr<GameObject> object, const std::string& desiredName)
{
    const std::string finalName = GenerateUniqueName(m_ObjectsUPtrMap, desiredName);

    m_ObjectsUPtrMap[finalName] = std::move(object);
    m_ObjectsUPtrMap[finalName]->SetName(finalName);
    return m_ObjectsUPtrMap[finalName].get();
}

diji::GameObject* diji::Scene::AddObjectToCanvas(std::unique_ptr<GameObject> object, const std::string& desiredName)
{
    const std::string finalName = GenerateUniqueName(m_CanvasObjectsUPtrMap, desiredName);

    m_CanvasObjectsUPtrMap[finalName] = std::move(object);
    m_CanvasObjectsUPtrMap[finalName]->SetName(finalName);
    m_CanvasRenderMap[m_CanvasObjectsUPtrMap[finalName]->GetRenderLayer()].insert(m_CanvasObjectsUPtrMap[finalName].get());
    return m_CanvasObjectsUPtrMap[finalName].get();
}

diji::GameObject* diji::Scene::OverwriteGameObjectFromTemplate(const std::string& name, const GameObject* original)
{
    if (const auto it = m_ObjectsUPtrMap.find(name); it != m_ObjectsUPtrMap.end() && it->second != nullptr)
    {
        DestroyFromChunks(it);
        RemoveFromAlwaysRender(it->second.get(), it->second->GetRenderLayer());
        it->second->OnDestroy();
    }
    
    m_ObjectsUPtrMap[name] = std::make_unique<GameObject>();
    original->CreateDuplicate(m_ObjectsUPtrMap[name].get());
    m_ObjectsUPtrMap[name]->SetName(name);

    return m_ObjectsUPtrMap[name].get();
}

diji::GameObject* diji::Scene::OverwriteCanvasObjectFromTemplate(const std::string& name, const GameObject* original)
{
    if (m_CanvasObjectsUPtrMap.contains(name))
    {
        m_CanvasRenderMap[m_CanvasObjectsUPtrMap[name]->GetRenderLayer()].erase(m_CanvasObjectsUPtrMap[name].get());
        m_CanvasObjectsUPtrMap[name]->OnDestroy();
    }

    m_CanvasObjectsUPtrMap[name] = std::make_unique<GameObject>();
    original->CreateDuplicate(m_CanvasObjectsUPtrMap[name].get());
    m_CanvasObjectsUPtrMap[name]->SetName(name);
    m_CanvasRenderMap[m_CanvasObjectsUPtrMap[name]->GetRenderLayer()].insert(m_CanvasObjectsUPtrMap[name].get());

    return m_CanvasObjectsUPtrMap[name].get();
}

diji::GameObject* diji::Scene::OverwriteObjectInScene(std::unique_ptr<GameObject> object, const std::string& name)
{
    if (const auto it = m_ObjectsUPtrMap.find(name); it != m_ObjectsUPtrMap.end() && it->second != nullptr)
    {
        DestroyFromChunks(it);
        RemoveFromAlwaysRender(it->second.get(), it->second->GetRenderLayer());
        it->second->OnDestroy();
    }

    m_ObjectsUPtrMap[name] = std::move(object);
    m_ObjectsUPtrMap[name]->SetName(name);
    return m_ObjectsUPtrMap[name].get();
}

diji::GameObject* diji::Scene::OverwriteObjectInCanvas(std::unique_ptr<GameObject> object, const std::string& name)
{
    if (m_CanvasObjectsUPtrMap.contains(name))
    {
        m_CanvasRenderMap[m_CanvasObjectsUPtrMap[name]->GetRenderLayer()].erase(m_CanvasObjectsUPtrMap[name].get());
        m_CanvasObjectsUPtrMap[name]->OnDestroy();
    }

    m_CanvasObjectsUPtrMap[name] = std::move(object);
    m_CanvasObjectsUPtrMap[name]->SetName(name);
    m_CanvasRenderMap[m_CanvasObjectsUPtrMap[name]->GetRenderLayer()].insert(m_CanvasObjectsUPtrMap[name].get());
    return m_CanvasObjectsUPtrMap[name].get();
}

void diji::Scene::Remove(const GameObject* object)
{
    m_CanvasRenderMap[object->GetRenderLayer()].erase(object);
    if (RemoveFromContainer(m_ObjectsUPtrMap, object)) return;
    if (RemoveFromContainer(m_CanvasObjectsUPtrMap, object)) return;

#ifdef _DEBUG
    assert(false && "Attempted to remove unknown GameObject");
#endif
}

void diji::Scene::RemoveAll()
{
    m_ObjectsUPtrMap = std::unordered_map<std::string, std::unique_ptr<GameObject>>();
    m_RenderChunks = std::unordered_map<GameObject::ChunkCoord, RenderChunk, ChunkCoordHasher>();
    m_RenderChunkModifications = std::vector<RenderChunkModification>();
    m_AlwaysRender = std::map<GameObject::RenderLayer, std::unordered_set<const GameObject*>>();
    m_IsDrawCacheDirty = true;
    m_CanvasObjectsUPtrMap = std::unordered_map<std::string, std::unique_ptr<GameObject>>();
    m_CanvasRenderMap = std::map<int, std::unordered_set<const GameObject*>>();
}

diji::GameObject* diji::Scene::GetGameObject(const std::string& name) const
{
    auto it = m_ObjectsUPtrMap.find(name);
    if (it != m_ObjectsUPtrMap.end())
        return it->second.get();

    it = m_CanvasObjectsUPtrMap.find(name);
    if (it != m_CanvasObjectsUPtrMap.end())
        return it->second.get();

    return nullptr;
}

std::string diji::Scene::GetGameObjectName(const GameObject* object) const // todo: add canvas and render on top versions ?
{
    for (const auto& [name, gameObject] : m_ObjectsUPtrMap)
    {
        if (gameObject.get() == object)
        {
            return name;
        }
    }
    throw std::runtime_error("GameObject not found in the scene.");
}

void diji::Scene::ChangeViewCenter(const int idx, const sf::Vector2f& newCenter)
{
    m_MultiplayerViews.at(idx).SetCenter(newCenter);
}

void diji::Scene::SetViewParameters(const int idx, Transform* target, const bool isFollowing, const sf::Vector2f& offset)
{
    m_MultiplayerViews.at(idx).SetTargetTransform(target);
    m_MultiplayerViews.at(idx).SetIsFollowing(isFollowing);
    m_MultiplayerViews.at(idx).SetOffset(offset);
}

sf::Vector2i diji::Scene::GetScreenPosition(const sf::Vector2f& worldCoords) const
{
    if (m_MainCameraCompPtr)
        return window::g_window_ptr->mapCoordsToPixel(worldCoords, m_MainCameraCompPtr->GetCameraView());

    return window::g_window_ptr->mapCoordsToPixel(worldCoords); // Use default view
}

sf::Vector2f diji::Scene::GetWorldPositionFromScreen(const sf::Vector2i& screenCoords) const
{
    if (m_MainCameraCompPtr)
        return window::g_window_ptr->mapPixelToCoords(screenCoords, m_MainCameraCompPtr->GetCameraView());

    return window::g_window_ptr->mapPixelToCoords(screenCoords); // Use default view
}

void diji::Scene::SetGameObjectAsCanvasObject(const std::string& name)
{
    const auto it = m_ObjectsUPtrMap.find(name);
    if (it != m_ObjectsUPtrMap.end())
    {
        RemoveFromChunk(it);
        m_CanvasObjectsUPtrMap[name] = std::move(it->second);
        m_CanvasRenderMap[m_CanvasObjectsUPtrMap[name]->GetRenderLayer()].insert(m_CanvasObjectsUPtrMap[name].get());
        m_ObjectsUPtrMap.erase(it);
        return;
    }

    throw std::runtime_error("GameObject with the given name does not exist in the scene.");
}

void diji::Scene::SetGameObjectAsCanvasObject(const GameObject* object)
{
    SetGameObjectAsCanvasObject(object->GetName());
}

void diji::Scene::SetCanvasObjectAsGameObject(const GameObject* object)
{
    const std::string& name = object->GetName();
    const auto it = m_CanvasObjectsUPtrMap.find(name);
    if (it != m_CanvasObjectsUPtrMap.end())
    {
        m_CanvasRenderMap[it->second->GetRenderLayer()].erase(it->second.get());
        m_ObjectsUPtrMap[name] = std::move(it->second);
        m_CanvasObjectsUPtrMap.erase(it);
        RegisterToChunk(m_ObjectsUPtrMap[name].get());
        return;
    }
    
    throw std::runtime_error("GameObject with the given name does not exist in the scene.");
}

void diji::Scene::SetMultiplayerSplitScreen(const int numPlayers)
{
    m_MultiplayerViews = std::vector<SplitScreenView>();
    m_IsUsingMultiplayerViews = true;

    switch (numPlayers)
    {
    case 1:
        m_IsUsingMultiplayerViews = false;
        break;
    case 2:
        {
            // Two players: left and right
            SplitScreenView leftView    (sf::FloatRect(sf::Vector2{ 0.0f, 0.0f  }, sf::Vector2{ 0.5f, 1.0f }));
            SplitScreenView rightView   (sf::FloatRect(sf::Vector2{ 0.5f, 0.0f }, sf::Vector2{ 0.5f, 1.0f }));

            m_MultiplayerViews.emplace_back(leftView);
            m_MultiplayerViews.emplace_back(rightView);
            break;
        }
    case 3:
        {
            // Three players: two top, one bottom (wider)
            SplitScreenView topLeft (sf::FloatRect(sf::Vector2{ 0.0f, 0.0f  }, sf::Vector2{ 0.5f, 0.5f }));
            SplitScreenView topRight(sf::FloatRect(sf::Vector2{ 0.5f, 0.0f }, sf::Vector2{ 0.5f, 0.5f }));
            SplitScreenView bottom  (sf::FloatRect(sf::Vector2{ 0.0f, 0.5f }, sf::Vector2{ 1.0f, 0.5f  }));

            m_MultiplayerViews.emplace_back(topLeft);
            m_MultiplayerViews.emplace_back(topRight);
            m_MultiplayerViews.emplace_back(bottom);
            break;
        }
    case 4:
        {
            // Four players: 2x2 grid
            SplitScreenView topLeft     (sf::FloatRect(sf::Vector2{ 0.0f, 0.0f   }, sf::Vector2{ 0.5f, 0.5f }));
            SplitScreenView topRight    (sf::FloatRect(sf::Vector2{ 0.5f, 0.0f  }, sf::Vector2{ 0.5f, 0.5f }));
            SplitScreenView bottomLeft  (sf::FloatRect(sf::Vector2{ 0.0f, 0.5f  }, sf::Vector2{ 0.5f, 0.5f }));
            SplitScreenView bottomRight (sf::FloatRect(sf::Vector2{ 0.5f, 0.5f }, sf::Vector2{ 0.5f, 0.5f }));

            m_MultiplayerViews.emplace_back(topLeft);
            m_MultiplayerViews.emplace_back(topRight);
            m_MultiplayerViews.emplace_back(bottomLeft);
            m_MultiplayerViews.emplace_back(bottomRight);
            break;
        }
    default:
        throw std::invalid_argument("Invalid number of players. Must be 2, 3, or 4.");
    }

    m_MultiplayerViewsCopy = m_MultiplayerViews;
}

void diji::Scene::SetGameObjectAsStaticBackground(const std::string& name)
{
    const auto it = m_ObjectsUPtrMap.find(name);
    if (it != m_ObjectsUPtrMap.end())
    {
        RemoveFromChunk(it);
        m_StaticBackgroundObjUPtr = std::move(it->second);
        m_ObjectsUPtrMap.erase(it);
    }
    else
    {
        throw std::runtime_error("GameObject with the given name does not exist in the scene.");
    }
}

void diji::Scene::SetGameObjectAsStaticBackground(const GameObject* object)
{
    SetGameObjectAsStaticBackground(object->GetName());
}

void diji::Scene::ValidateCollidersAfterDestroy(const std::unordered_set<const Collider*>& destroyedColliders)
{
    if (destroyedColliders.empty()) return;

    // todo: multi-thread?
    for (const auto& gameObject : m_ObjectsUPtrMap | std::views::values)
    {
        Collider* collider = gameObject->GetCollider();
        if (collider == nullptr) continue;

        collider->RemoveDestroyedColliders(destroyedColliders);
    }
}

void diji::Scene::SetToAlwaysRender(const GameObject* object, const bool shouldAlwaysRender)
{
    if (shouldAlwaysRender)
    {
        const auto it = m_ObjectsUPtrMap.find(object->GetName());
        if (it != m_ObjectsUPtrMap.end() && IsAlwaysRendered(object, object->GetRenderLayer()) == false)
        {
            RemoveFromChunk(it);
            m_AlwaysRender[object->GetRenderLayer()].insert(object);
        }
    }
    else
    {
        if (IsAlwaysRendered(object, object->GetRenderLayer()))
        {
            RemoveFromAlwaysRender(object, object->GetRenderLayer());

            const GameObject::ChunkCoord chunk = WorldToChunk(object->GetRootComponent()->GetWorldPosition());
            m_RenderChunkModifications.push_back({ .object = object, .chunk = chunk, .layer = object->GetRenderLayer(), .shouldAdd = true });
        }
    }
}

void diji::Scene::SetMainCamera(const GameObject* cameraObject)
{
    m_MainCameraObjPtr = const_cast<GameObject*>(cameraObject);
    m_MainCameraCompPtr = m_MainCameraObjPtr->GetComponent<Camera>();
}

void diji::Scene::DrawGameObjects() const
{
    auto [min, max] = GetVisibleChunkRange(window::g_window_ptr->getView());
    min.x -= 1;
    min.y -= 1;
    max.x += 1;
    max.y += 1;

    // todo: rework or remove always render. it is drawn before every chunk regardless of render layers, so chunk objects can never go behind always rendered objects
    for (const auto& gameObjects : m_AlwaysRender | std::views::values)
    {
        for (const GameObject* gameObject : gameObjects)
            gameObject->Render();
    }

    if (m_IsDrawCacheDirty || (min == m_CachedDrawMin) == false || (max == m_CachedDrawMax) == false)
        RebuildDrawCache(min, max);

    for (const std::unordered_set<const GameObject*>* objects : m_CachedDrawSets)
    {
        for (const GameObject* obj : *objects)
            obj->Render();
    }
}

void diji::Scene::RebuildDrawCache(const GameObject::ChunkCoord& min, const GameObject::ChunkCoord& max) const
{
    m_CachedDrawMin = min;
    m_CachedDrawMax = max;
    m_IsDrawCacheDirty = false;

    m_VisibleRenderChunks.clear();
    m_VisibleRenderLayers.clear();
    for (int y = min.y; y <= max.y; ++y)
    {
        for (int x = min.x; x <= max.x; ++x)
        {
            GameObject::ChunkCoord coord{ .x= x, .y= y};

            auto it = m_RenderChunks.find(coord);
            if (it == m_RenderChunks.end())
                continue;

            m_VisibleRenderChunks.push_back(&it->second);
            for (const GameObject::RenderLayer layer : it->second.objects | std::views::keys)
                m_VisibleRenderLayers.push_back(layer);
        }
    }

    std::ranges::sort(m_VisibleRenderLayers);
    const auto [firstDuplicate, lastDuplicate] = std::ranges::unique(m_VisibleRenderLayers);
    m_VisibleRenderLayers.erase(firstDuplicate, lastDuplicate);

    m_CachedDrawSets.clear();
    for (const GameObject::RenderLayer layer : m_VisibleRenderLayers)
    {
        for (const RenderChunk* chunk : m_VisibleRenderChunks)
        {
            if (const auto it = chunk->objects.find(layer); it != chunk->objects.end())
                m_CachedDrawSets.push_back(&it->second);
        }
    }
}

std::string diji::Scene::GenerateUniqueName(const std::unordered_map<std::string, std::unique_ptr<GameObject>>& objectMap, const std::string& baseName)
{
    size_t pos = baseName.size();
    while (pos > 0 && std::isdigit(static_cast<unsigned char>(baseName[pos - 1])))
        --pos;

    const std::string strippedName = baseName.substr(0, pos);
    const bool baseHasNumber = pos < baseName.size();
    unsigned long long parsedSuffix = 0;

    if (baseHasNumber)
    {
        const auto begin = baseName.data() + pos;
        const auto end   = baseName.data() + baseName.size();
        auto [charPtr, errc] = std::from_chars(begin, end, parsedSuffix);
        if (errc != std::errc())
            throw std::invalid_argument("what the fuck did you do cuh?");
    }

    auto &idx = m_NameIndexUMap[strippedName];

    if (objectMap.contains(baseName) == false)
    {
        idx = baseHasNumber ? parsedSuffix + 1ULL : 1ULL;
        return baseName;
    }
    
    if (idx == 0)
        idx = baseHasNumber ? parsedSuffix + 1ULL : 1ULL;
    
    std::string finalName;
    finalName.reserve(strippedName.size() + 32);

    for (;; ++idx)
    {
        finalName = strippedName;
        char buf[32];
        auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), idx);
        finalName.append(buf, ptr - buf);

        if (objectMap.contains(finalName) == false)
        {
            m_NameIndexUMap[strippedName] = idx + 1ULL;
            return finalName;
        }
    }
}

// todo: register using visual bounds and store in multiple chunks
void diji::Scene::RegisterToChunk(const GameObject* object)
{
    if (object == nullptr) return;

    const sf::Vector2f pos = object->GetRootComponent()->GetWorldPosition();
    const GameObject::ChunkCoord newCoord = WorldToChunk(pos);
    const GameObject::ChunkCoord oldCoord = object->GetChunkCoord();

    if (object->IsInRenderChunk() && oldCoord == newCoord)
        return;

    if (IsAlwaysRendered(object, object->GetRenderLayer()))
        return;

    const auto it = m_ObjectsUPtrMap.find(object->GetName());
    if (it == m_ObjectsUPtrMap.end() || it->second.get() != object)
        return;

    RemovePendingChunkModifications(object);

    m_RenderChunkModifications.push_back({.object= object, .chunk= oldCoord, .layer= object->GetChunkRenderLayer(), .shouldAdd=false});
    m_RenderChunkModifications.push_back({.object= object, .chunk= newCoord, .layer= object->GetRenderLayer(), .shouldAdd= true});
}

std::pair<diji::GameObject::ChunkCoord, diji::GameObject::ChunkCoord> diji::Scene::GetVisibleChunkRange(const sf::View& view) const
{
    const sf::Vector2f center = view.getCenter();
    const sf::Vector2f size = view.getSize();

    const sf::Vector2f topLeft{ center.x - size.x * 0.5f, center.y - size.y * 0.5f };
    const sf::Vector2f bottomRight{ center.x + size.x * 0.5f, center.y + size.y * 0.5f };

    GameObject::ChunkCoord min = WorldToChunk(topLeft);
    GameObject::ChunkCoord max = WorldToChunk(bottomRight);

    return { min, max };
}

void diji::Scene::RemoveFromChunk(const std::unordered_map<std::string, std::unique_ptr<GameObject>>::iterator& it)
{
    if (it->second == nullptr) return;

    const auto* object = it->second.get();

    std::erase_if(m_RenderChunkModifications, [object](const auto& modification) { return modification.object == object && modification.shouldAdd; });
    m_RenderChunkModifications.push_back({ .object = object, .chunk = object->GetChunkCoord(), .layer = object->GetChunkRenderLayer(), .shouldAdd = false });
}

void diji::Scene::DestroyFromChunks(const std::unordered_map<std::string, std::unique_ptr<GameObject>>::iterator& it)
{
    if (it->second == nullptr)
        return;

    const auto* object = it->second.get();
    const auto chunk = object->GetChunkCoord();
    const auto layer = object->GetChunkRenderLayer();

    std::erase_if(m_RenderChunkModifications, [object](const auto& modification) { return modification.object == object; });

    if (const auto chunkIt = m_RenderChunks.find(chunk); chunkIt != m_RenderChunks.end())
    {
        if (const auto layerIt = chunkIt->second.objects.find(layer); layerIt != chunkIt->second.objects.end())
        {
            layerIt->second.erase(object);
            if (layerIt->second.empty())
            {
                chunkIt->second.objects.erase(layerIt);
                m_IsDrawCacheDirty = true;
            }
        }

        if (chunkIt->second.objects.empty())
        {
            m_RenderChunks.erase(chunkIt);
            m_IsDrawCacheDirty = true;
        }
    }
}

void diji::Scene::UpdateGameObjectRenderLayerInChunk(const GameObject* gameObject, const GameObject::RenderLayer oldLayer)
{
    if (gameObject == nullptr)
        return;

    const auto coords = gameObject->GetChunkCoord();
    const auto newLayer = gameObject->GetRenderLayer();

    if (oldLayer == newLayer)
        return;

    if (const auto canvasIt = m_CanvasObjectsUPtrMap.find(gameObject->GetName()); canvasIt != m_CanvasObjectsUPtrMap.end() && canvasIt->second.get() == gameObject)
    {
        if (const auto layerIt = m_CanvasRenderMap.find(oldLayer); layerIt != m_CanvasRenderMap.end())
        {
            layerIt->second.erase(gameObject);
            if (layerIt->second.empty())
                m_CanvasRenderMap.erase(layerIt);
        }

        m_CanvasRenderMap[newLayer].insert(gameObject);
        return;
    }

    if (const auto worldIt = m_ObjectsUPtrMap.find(gameObject->GetName()); worldIt == m_ObjectsUPtrMap.end() || worldIt->second.get() != gameObject)
        return;

    if (IsAlwaysRendered(gameObject, oldLayer))
    {
        RemoveFromAlwaysRender(gameObject, oldLayer);
        m_AlwaysRender[newLayer].insert(gameObject);
        return;
    }

    RemovePendingChunkModifications(gameObject);

    m_RenderChunkModifications.push_back({ .object= gameObject, .chunk= coords, .layer= gameObject->GetChunkRenderLayer(), .shouldAdd= false});
    m_RenderChunkModifications.push_back({ .object= gameObject, .chunk= WorldToChunk(gameObject->GetRootComponent()->GetWorldPosition()), .layer= newLayer, .shouldAdd= true});
}

bool diji::Scene::IsAlwaysRendered(const GameObject* object, const GameObject::RenderLayer layer) const
{
    const auto it = m_AlwaysRender.find(layer);
    return it != m_AlwaysRender.end() && it->second.contains(object);
}

void diji::Scene::RemoveFromAlwaysRender(const GameObject* object, const GameObject::RenderLayer layer)
{
    const auto it = m_AlwaysRender.find(layer);
    if (it == m_AlwaysRender.end()) return;

    it->second.erase(object);
    if (it->second.empty())
        m_AlwaysRender.erase(it);
}

void diji::Scene::RemovePendingChunkModifications(const GameObject* object)
{
    std::erase_if(m_RenderChunkModifications, [object](const auto& modification)
    {
        return modification.object == object;
    });
}

void diji::Scene::ProcessRenderChunkModifications()
{
    for (const auto& [object, chunk, layer, shouldAdd] : m_RenderChunkModifications)
    {
        auto it = m_RenderChunks.find(chunk);

        if (shouldAdd)
        {
            if (it == m_RenderChunks.end() || it->second.objects.contains(layer) == false)
                m_IsDrawCacheDirty = true;

            m_RenderChunks[chunk].objects[layer].insert(object);
            object->SetChunkCoord(chunk, layer);
        }
        else if (it != m_RenderChunks.end())
        {
            if (const auto layerIt = it->second.objects.find(layer); layerIt != it->second.objects.end())
            {
                if (layerIt->second.erase(object) > 0)
                    object->ClearChunkCoord();

                if (layerIt->second.empty())
                {
                    it->second.objects.erase(layerIt);
                    m_IsDrawCacheDirty = true;
                }
            }

            if (it->second.objects.empty())
            {
                m_RenderChunks.erase(it);
                m_IsDrawCacheDirty = true;
            }
        }
    }

    m_RenderChunkModifications.clear();
}
