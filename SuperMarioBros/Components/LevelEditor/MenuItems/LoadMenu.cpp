#include "LoadMenu.h"

#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <iterator>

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

    ShowEntries(GetMenuEntries());
    CloseMenu();
}

bool superMarioBros::LoadMenu::ActivateMenu()
{
    m_WarpTargetStage = LevelEditorManager::GetInstance().IsWaitingForWarpTarget() ? WarpTargetStage::ChoosingType : WarpTargetStage::None;

    ShowEntries(GetMenuEntries());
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
    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();

    switch (m_WarpTargetStage)
    {
    case WarpTargetStage::ChoosingType:
    {
        if (m_SpecialMenuIndex == 0 || m_SpecialMenuIndex == 2)
        {
            m_WarpTargetStage = m_SpecialMenuIndex == 0 ? WarpTargetStage::ChoosingMap : WarpTargetStage::ChoosingLevel;
            ShowEntries(GetMenuEntries());
            return true;
        }

        m_WarpTargetStage = WarpTargetStage::None;

        const std::string exitMap = levelEditorManager.GetExitMap();
        AddNewName(exitMap);
        levelEditorManager.CompleteOneWayWarp(exitMap);
        return false;
    }

    case WarpTargetStage::ChoosingMap:
    {
        m_WarpTargetStage = WarpTargetStage::None;

        std::string targetMap = m_LevelData[m_SpecialMenuIndex].Name;
        if (m_SpecialMenuIndex == 0)
        {
            targetMap = levelEditorManager.CreateBonusMap();
            AddNewName(targetMap);
        }

        levelEditorManager.SetPendingWarpTarget(targetMap);
        return false;
    }

    case WarpTargetStage::ChoosingLevel:
        m_WarpTargetStage = WarpTargetStage::None;
        levelEditorManager.CompleteLevelWarp(m_LevelData[m_SpecialMenuIndex].Name);
        return false;

    case WarpTargetStage::None:
        break;
    }

    if (m_SpecialMenuIndex == 0)
        levelEditorManager.LoadNewLevel();
    else
        levelEditorManager.LoadLevel(m_LevelData[m_SpecialMenuIndex].Name);
    
    return false;
}

bool superMarioBros::LoadMenu::Return()
{
    if (m_WarpTargetStage != WarpTargetStage::None)
    {
        m_WarpTargetStage = WarpTargetStage::None;
        LevelEditorManager::GetInstance().CancelPendingWarp();
    }

    return false;
}

void superMarioBros::LoadMenu::AddNewName(const std::string& newLevelName)
{
    if (std::ranges::find(m_LevelNames, newLevelName) != m_LevelNames.end())
        return;
    
    m_LevelNames.emplace_back(newLevelName);
}

std::vector<std::string> superMarioBros::LoadMenu::GetMenuEntries() const
{
    switch (m_WarpTargetStage)
    {
    case WarpTargetStage::ChoosingType:
        return { "Bonus Area", "Exit Area", "Warp Zone" };

    case WarpTargetStage::ChoosingMap:
    {
        std::vector<std::string> entries{ "New Bonus Area" };
        std::ranges::copy(LevelEditorManager::GetInstance().GetMapNames(MapType::Bonus), std::back_inserter(entries));
        return entries;
    }

    case WarpTargetStage::ChoosingLevel:
        return LevelEditorManager::GetLevelOrderNames();

    case WarpTargetStage::None:
        break;
    }

    std::vector<std::string> entries{ "New Level" };
    std::ranges::copy(m_LevelNames, std::back_inserter(entries));
    return entries;
}

void superMarioBros::LoadMenu::ShowEntries(const std::vector<std::string>& entries)
{
    for (const diji::GameObject* entryObject : m_LevelNameObjects)
        entryObject->Destroy();

    m_LevelNameObjects.clear();
    m_LevelData.clear();

    const float xPos = m_TransformCompPtr->GetWorldPosition().x + m_EditorData.loadMenuInitialSpacing;
    float yPos = m_TransformCompPtr->GetWorldPosition().y + m_EditorData.loadMenuInitialSpacing;

    for (const std::string& entry : entries)
    {
        yPos += m_EditorData.loadMenuItemSpacing;
        CreateMenuItem(entry, xPos, yPos);
    }

    m_SpecialMenuIndex = 0;
    m_MenuArrow->SetObjectPosition(m_LevelData[m_SpecialMenuIndex].Position);
}

void superMarioBros::LoadMenu::CreateMenuItem(const std::string& levelName, const float xPos, const float yPos)
{
    const auto& levelNameObject = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_LevelName", m_ItemTemplateUPtr.get(), sf::Vector2f{ xPos, yPos });
    m_LevelNameObjects.emplace_back(levelNameObject);

    auto& textComp = levelNameObject->GetComponent<diji::TextComp>()->GetText();
    textComp.setString(levelName);

    const sf::FloatRect bounds = textComp.getGlobalBounds();
    const sf::Vector2f pos = { levelNameObject->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing, yPos };
    m_LevelData.emplace_back(LoadingLevelData{ .Position= pos, .Name= levelName });
}
