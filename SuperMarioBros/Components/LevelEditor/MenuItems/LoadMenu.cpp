#include "LoadMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cctype>
#include <iterator>
#include <ranges>
#include <regex>
#include <string>

void superMarioBros::LoadMenu::Init()
{
    m_ItemTemplateUPtr = std::make_unique<diji::GameObject>();
    m_ItemTemplateUPtr->AddComponent<diji::TextComp>("level name", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->GetText().setCharacterSize(25);
    m_ItemTemplateUPtr->GetComponent<diji::TextComp>()->SetCentered(true);
    m_ItemTemplateUPtr->AddComponent<diji::Render>();

    m_TransformCompPtr = GetOwner()->GetRootComponent();
    m_Panel = MarioHelpers::SpawnCanvasPanel("ZZ_LoadMenuPanel");
}

void superMarioBros::LoadMenu::Start()
{
    OpenStage(MenuStage::Root);
    CloseMenu();
}

bool superMarioBros::LoadMenu::ActivateMenu()
{
    OpenStage(LevelEditorManager::GetInstance().IsWaitingForWarpTarget() ? MenuStage::WarpType : MenuStage::Root);
    m_MenuArrow->SetActive(true);
    return true;
}

void superMarioBros::LoadMenu::CloseMenu()
{
    for (const auto level : m_LevelNameObjects)
        level->SetActive(false);

    m_Panel->ClearTargets();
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
    if (m_SpecialMenuIndex == static_cast<int>(m_LevelData.size()) - 1)
        return GoBack();

    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const std::string& selectedName = m_LevelData[m_SpecialMenuIndex].Name;

    switch (m_MenuStage)
    {
    case MenuStage::Root:
        if (m_SpecialMenuIndex == 0)
        {
            levelEditorManager.LoadNewLevel();
            return false;
        }

        OpenStage(m_SpecialMenuIndex == 1 ? MenuStage::Levels : m_SpecialMenuIndex == 2 ? MenuStage::BonusAreas : MenuStage::SpecialAreas);
        return true;

    case MenuStage::Levels:
    {
        const std::map<int, std::vector<std::string>> levelsByWorld = GetLevelsByWorld();
        m_SelectedWorld = std::next(levelsByWorld.begin(), m_SpecialMenuIndex)->first;
        OpenStage(MenuStage::World);
        return true;
    }

    case MenuStage::World:
    case MenuStage::BonusAreas:
    case MenuStage::SpecialAreas:
        levelEditorManager.LoadLevel(selectedName);
        return false;

    case MenuStage::WarpType:
    {
        if (IsBonusAreaWarp())
        {
            if (m_SpecialMenuIndex == 1)
            {
                OpenStage(MenuStage::WarpLevel);
                return true;
            }

            m_MenuStage = MenuStage::Root;
            levelEditorManager.CompleteBonusAreaExit();
            return false;
        }

        if (m_SpecialMenuIndex == 0 || m_SpecialMenuIndex == 2)
        {
            OpenStage(m_SpecialMenuIndex == 0 ? MenuStage::WarpMap : MenuStage::WarpLevel);
            return true;
        }

        m_MenuStage = MenuStage::Root;
        levelEditorManager.CompleteOneWayWarp(levelEditorManager.GetExitMap());
        return false;
    }

    case MenuStage::WarpMap:
    {
        m_MenuStage = MenuStage::Root;

        std::string targetMap = selectedName;
        if (m_SpecialMenuIndex == 0)
            targetMap = levelEditorManager.CreateBonusMap();

        levelEditorManager.SetPendingWarpTarget(targetMap);
        return false;
    }

    case MenuStage::WarpLevel:
        m_MenuStage = MenuStage::Root;
        levelEditorManager.CompleteLevelWarp(selectedName);
        return false;
    }

    return false;
}

bool superMarioBros::LoadMenu::Return()
{
    return GoBack();
}

bool superMarioBros::LoadMenu::GoBack()
{
    switch (m_MenuStage)
    {
    case MenuStage::Levels:
        OpenStage(MenuStage::Root, 1);
        return true;

    case MenuStage::BonusAreas:
        OpenStage(MenuStage::Root, 2);
        return true;

    case MenuStage::SpecialAreas:
        OpenStage(MenuStage::Root, 3);
        return true;

    case MenuStage::World:
    {
        const std::map<int, std::vector<std::string>> levelsByWorld = GetLevelsByWorld();
        const auto worldIt = levelsByWorld.find(m_SelectedWorld);
        OpenStage(MenuStage::Levels, worldIt != levelsByWorld.end() ? static_cast<int>(std::distance(levelsByWorld.begin(), worldIt)) : 0);
        return true;
    }

    case MenuStage::WarpMap:
        OpenStage(MenuStage::WarpType, 0);
        return true;

    case MenuStage::WarpLevel:
        OpenStage(MenuStage::WarpType, IsBonusAreaWarp() ? 1 : 2);
        return true;

    case MenuStage::WarpType:
        m_MenuStage = MenuStage::Root;
        LevelEditorManager::GetInstance().CancelPendingWarp();
        return false;

    case MenuStage::Root:
        break;
    }

    return false;
}

void superMarioBros::LoadMenu::OpenStage(const MenuStage stage, const int selectedIndex)
{
    m_MenuStage = stage;
    ShowEntries(GetMenuEntries(), selectedIndex);
}

std::vector<std::string> superMarioBros::LoadMenu::GetMenuEntries() const
{
    std::vector<std::string> entries;

    switch (m_MenuStage)
    {
    case MenuStage::Root:
        entries = { "New Level", "Levels", "Bonus Areas", "Special Areas" };
        break;

    case MenuStage::Levels:
        for (const int world : GetLevelsByWorld() | std::views::keys)
            entries.push_back("World " + std::to_string(world));
        break;

    case MenuStage::World:
    {
        const std::map<int, std::vector<std::string>> levelsByWorld = GetLevelsByWorld();
        if (const auto worldIt = levelsByWorld.find(m_SelectedWorld); worldIt != levelsByWorld.end())
            entries = worldIt->second;
        break;
    }

    case MenuStage::BonusAreas:
        entries = LevelEditorManager::GetInstance().GetMapNames(MapType::Bonus);
        SortAlphabetically(entries);
        break;

    case MenuStage::SpecialAreas:
        entries = GetSpecialAreas();
        break;

    case MenuStage::WarpType:
        entries = IsBonusAreaWarp() ? std::vector<std::string>{ "Bonus Area Exit", "Warp Zone" } : std::vector<std::string>{ "Bonus Area", "Exit Area", "Warp Zone" };
        break;

    case MenuStage::WarpMap:
    {
        entries = { "New Bonus Area" };
        std::vector<std::string> bonusMaps = LevelEditorManager::GetInstance().GetMapNames(MapType::Bonus);
        SortAlphabetically(bonusMaps);
        std::ranges::copy(bonusMaps, std::back_inserter(entries));
        break;
    }

    case MenuStage::WarpLevel:
        entries = LevelEditorManager::GetLevelOrderNames();
        break;
    }

    entries.push_back(RETURN_ENTRY);
    return entries;
}

bool superMarioBros::LoadMenu::IsBonusAreaWarp()
{
    return LevelEditorManager::GetInstance().GetCurrentMapInfo().type == MapType::Bonus;
}

std::map<int, std::vector<std::string>> superMarioBros::LoadMenu::GetLevelsByWorld()
{
    static const std::regex worldPattern{ R"((\d+)-\d+)" };

    std::map<int, std::vector<std::string>> levelsByWorld;
    for (const std::string& mapName : LevelEditorManager::GetInstance().GetMapNames(MapType::Level))
    {
        std::smatch match;
        if (std::regex_search(mapName, match, worldPattern))
            levelsByWorld[std::stoi(match[1].str())].push_back(mapName);
    }

    for (std::vector<std::string>& levels : levelsByWorld | std::views::values)
        SortAlphabetically(levels);

    return levelsByWorld;
}

std::vector<std::string> superMarioBros::LoadMenu::GetSpecialAreas()
{
    static const std::regex worldPattern{ R"((\d+)-\d+)" };
    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();

    std::vector<std::string> specialAreas = levelEditorManager.GetMapNames(MapType::Exit);
    for (const std::string& mapName : levelEditorManager.GetMapNames(MapType::Level))
    {
        if (std::regex_search(mapName, worldPattern) == false)
            specialAreas.push_back(mapName);
    }

    SortAlphabetically(specialAreas);
    return specialAreas;
}

void superMarioBros::LoadMenu::SortAlphabetically(std::vector<std::string>& names)
{
    std::ranges::sort(names, [](const std::string& left, const std::string& right)
    {
        return std::ranges::lexicographical_compare(left, right, [](const char leftChar, const char rightChar)
        {
            return std::tolower(static_cast<unsigned char>(leftChar)) < std::tolower(static_cast<unsigned char>(rightChar));
        });
    });
}

void superMarioBros::LoadMenu::ShowEntries(const std::vector<std::string>& entries, const int selectedIndex)
{
    for (const diji::GameObject* entryObject : m_LevelNameObjects)
        entryObject->Destroy();

    m_LevelNameObjects.clear();
    m_LevelData.clear();
    m_Panel->ClearTargets();

    const float xPos = m_TransformCompPtr->GetWorldPosition().x + m_EditorData.loadMenuInitialSpacing;
    float yPos = m_TransformCompPtr->GetWorldPosition().y + m_EditorData.loadMenuInitialSpacing;

    for (const std::string& entry : entries)
    {
        yPos += m_EditorData.loadMenuItemSpacing;
        CreateMenuItem(entry, xPos, yPos);
    }

    m_Panel->AddTarget(m_MenuArrow);
    m_SpecialMenuIndex = std::clamp(selectedIndex, 0, static_cast<int>(m_LevelData.size()) - 1);
    m_MenuArrow->SetObjectPosition(m_LevelData[m_SpecialMenuIndex].Position);
}

void superMarioBros::LoadMenu::CreateMenuItem(const std::string& levelName, const float xPos, const float yPos)
{
    const auto& levelNameObject = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_LevelName", m_ItemTemplateUPtr.get(), sf::Vector2f{ xPos, yPos });
    m_LevelNameObjects.emplace_back(levelNameObject);
    m_Panel->AddTarget(levelNameObject);

    auto& textComp = levelNameObject->GetComponent<diji::TextComp>()->GetText();
    textComp.setString(levelName);

    const sf::FloatRect bounds = textComp.getGlobalBounds();
    const sf::Vector2f pos = { levelNameObject->GetRootComponent()->GetWorldPosition().x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing, yPos };
    m_LevelData.emplace_back(LoadingLevelData{ .Position= pos, .Name= levelName });
}
