#include "LoadMenu.h"

#include "../../../Singletons/LevelEditorManager.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/Render.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"

void superMarioBros::LoadMenu::Init()
{
    m_ItemTemplateUPtr = std::make_unique<diji::GameObject>();
    m_ItemTemplateUPtr->AddComponent<diji::TextComp>("level name", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_ItemTemplateUPtr->AddComponent<diji::Render>();

    m_TransformCompPtr = GetOwner()->GetRootComponent();
}

void superMarioBros::LoadMenu::Start()
{
    m_LevelNames = LevelEditorManager::GetInstance().GetLevelNames();
    m_LevelNameObjects.reserve(m_LevelNames.size() + 1);
    m_LevelData.reserve(m_LevelNames.size() + 1);

    LoadMenuItems();
    CloseMenu();
}

bool superMarioBros::LoadMenu::ActivateMenu()
{
    for (const auto level : m_LevelNameObjects)
        level->SetActive(true);

    m_SpecialMenuIndex = 0;
    m_IsChoosingWarpTarget = LevelEditorManager::GetInstance().IsWaitingForWarpTarget();
    auto& firstEntryText = m_LevelNameObjects[0]->GetComponent<diji::TextComp>()->GetText();
    firstEntryText.setString(m_IsChoosingWarpTarget ? "New Bonus Area" : "New Level");
    m_LevelData[0].Position.x = m_LevelNameObjects[0]->GetRootComponent()->GetWorldPosition().x - firstEntryText.getGlobalBounds().size.x * 0.5f - m_EditorData.menuSelectorSpacing;

    m_MenuArrow->SetObjectPosition(sf::Vector2f{ m_LevelData[m_SpecialMenuIndex].Position });
    m_MenuArrow->SetActive(true);
    return true;
}

void superMarioBros::LoadMenu::CloseMenu()
{
    for (const auto level : m_LevelNameObjects)
        level->SetActive(false);

    m_MenuArrow->SetActive(false);
}

void superMarioBros::LoadMenu::Move(const sf::Vector2f& direction, const bool isStart)
{
    if (diji::Helpers::AreFloatEqual(direction.y, 0.0f) || isStart == false)
        return;

    const int count = static_cast<int>(m_LevelData.size());
    const int delta = direction.y > 0.0f ? 1 : -1;
    m_SpecialMenuIndex = (m_SpecialMenuIndex + delta + count) % count;
    
    m_MenuArrow->SetObjectPosition(m_LevelData[m_SpecialMenuIndex].Position);
}

bool superMarioBros::LoadMenu::Select()
{
    if (m_IsChoosingWarpTarget)
    {
        m_IsChoosingWarpTarget = false;

        if (m_SpecialMenuIndex == 0)
        {
            const std::string bonusMapName = LevelEditorManager::GetInstance().CreateBonusMap();
            CloseMenu();
            AddNewName(bonusMapName);
            LevelEditorManager::GetInstance().SetPendingWarpTarget(bonusMapName);
            return false;
        }

        LevelEditorManager::GetInstance().SetPendingWarpTarget(m_LevelData[m_SpecialMenuIndex].Name);
        return false;
    }

    if (m_SpecialMenuIndex == 0)
        LevelEditorManager::GetInstance().LoadNewLevel();
    else
        LevelEditorManager::GetInstance().LoadLevel(m_LevelData[m_SpecialMenuIndex].Name);
    
    return false;
}

bool superMarioBros::LoadMenu::Return()
{
    if (m_IsChoosingWarpTarget)
    {
        m_IsChoosingWarpTarget = false;
        LevelEditorManager::GetInstance().CancelPendingWarp();
    }

    return false;
}

void superMarioBros::LoadMenu::AddNewName(const std::string& newLevelName)
{
    if (std::ranges::find(m_LevelNames, newLevelName) != m_LevelNames.end())
        return;
    
    m_LevelNames.emplace_back(newLevelName);

    m_LevelNameObjects = std::vector<diji::GameObject*>();
    m_LevelData = std::vector<LoadingLevelData>();
    m_LevelNameObjects.reserve(m_LevelNames.size() + 1);
    m_LevelData.reserve(m_LevelNames.size() + 1);

    LoadMenuItems();
    CloseMenu();
}

void superMarioBros::LoadMenu::LoadMenuItems()
{
    const float xPos = m_TransformCompPtr->GetWorldPosition().x + m_EditorData.loadMenuInitialSpacing;
    float yPos = m_TransformCompPtr->GetWorldPosition().y + m_EditorData.loadMenuInitialSpacing;

    yPos += m_EditorData.loadMenuItemSpacing;
    CreateMenuItem("New Level", xPos, yPos);
    
    for (const std::string& levelName : m_LevelNames)
    {
        yPos += m_EditorData.loadMenuItemSpacing;
        CreateMenuItem(levelName, xPos, yPos);
    }
}

void superMarioBros::LoadMenu::CreateMenuItem(const std::string& levelName, const float xPos, const float yPos)
{
    const auto& levelNameObject = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_LevelName", m_ItemTemplateUPtr.get(), sf::Vector2f{ xPos, yPos });
    m_LevelNameObjects.emplace_back(levelNameObject);

    auto& textComp = levelNameObject->GetComponent<diji::TextComp>()->GetText();
    textComp.setString(levelName);

    const sf::FloatRect bounds = textComp.getGlobalBounds();
    const sf::Vector2f pos = sf::Vector2f{ levelNameObject->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing, yPos };
    m_LevelData.emplace_back(LoadingLevelData{ .Position= pos, .Name= levelName });
}
