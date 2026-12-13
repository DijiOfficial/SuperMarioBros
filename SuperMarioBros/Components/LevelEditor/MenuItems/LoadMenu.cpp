#include "LoadMenu.h"

#include "Engine/Components/Panel.h"
#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/JSONLoader.h"
#include "Engine/Singleton/SceneManager.h"
#include "../../../Helpers/LevelData.h"
#include "../../../Helpers/MarioHelpers.h"
#include "../../../Helpers/WebFileBridge.h"
#include "../../../Singletons/LevelEditorManager.h"

#include <algorithm>
#include <cctype>
#include <exception>
#include <iterator>
#include <optional>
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

    m_MessageText = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_LoadMessageText", m_ItemTemplateUPtr.get(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.3f });
    m_MessageText->SetActive(false);
    MarioHelpers::SpawnCanvasPanel("ZZ_LoadMessagePanel")->AddTarget(m_MessageText);
}

void superMarioBros::LoadMenu::Start()
{
    OpenStage(MenuStage::Root);
    CloseMenu();
}

void superMarioBros::LoadMenu::Update()
{
#ifdef __EMSCRIPTEN__
    if (const std::optional<WebResult> levelFile = WebFileBridge::TakeResult(WebRequest::LevelFile))
    {
        if (levelFile->isSuccess)
            ImportLevelFile(levelFile->text);
        else
            ShowMessage(levelFile->text);
    }

    if (const std::optional<WebResult> levelList = WebFileBridge::TakeResult(WebRequest::LevelList))
        HandleOnlineLevels(levelList->isSuccess, levelList->text);

    if (const std::optional<WebResult> vote = WebFileBridge::TakeResult(WebRequest::Vote))
        HandleVote(vote->isSuccess, vote->text);

    if (const std::optional<WebResult> deletion = WebFileBridge::TakeResult(WebRequest::Delete))
        HandleDelete(deletion->isSuccess, deletion->text);
#endif
}

bool superMarioBros::LoadMenu::ActivateMenu()
{
    OpenStage(LevelEditorManager::GetInstance().IsWaitingForWarpTarget() ? MenuStage::WarpType : MenuStage::Root);
    m_MenuArrow->SetActive(true);
    m_IsOpen = true;
    return true;
}

void superMarioBros::LoadMenu::CloseMenu()
{
    diji::TimerManager::GetInstance().ClearTimer(m_ScrollTimerHandle);
    m_IsOpen = false;

    for (const auto level : m_LevelNameObjects)
        level->SetActive(false);

    m_Panel->ClearTargets();
    m_MenuArrow->SetActive(false);
}

void superMarioBros::LoadMenu::Move(const sf::Vector2f& direction, const bool isStart)
{
    diji::TimerManager::GetInstance().ClearTimer(m_ScrollTimerHandle);
    if (diji::Helpers::AreFloatEqual(direction.y, 0.0f) || isStart == false)
        return;

    const int delta = direction.y > 0.0f ? 1 : -1;
    Step(delta, true);
    m_ScrollTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this, delta]()
    {
        Step(delta, false);
    }, m_EditorData.menuRepeatScrollDelay, true, m_EditorData.menuInitialScrollDelay);
}

bool superMarioBros::LoadMenu::Select()
{
    if (m_SpecialMenuIndex == static_cast<int>(m_Entries.size()) - 1)
        return GoBack();

    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    const std::string selectedName = m_Entries[m_SpecialMenuIndex];

    switch (m_MenuStage)
    {
    case MenuStage::Root:
        switch (m_SpecialMenuIndex)
        {
        case 0:
            levelEditorManager.LoadNewLevel();
            return false;
        case 1:
            OpenStage(MenuStage::Levels);
            return true;
        case 2:
            OpenStage(MenuStage::BonusAreas);
            return true;
        case 3:
            OpenStage(MenuStage::SpecialAreas);
            return true;
        case 4:
            OpenStage(MenuStage::CustomLevels);
            return true;
#ifdef __EMSCRIPTEN__
        case 5:
            m_OnlineLevels.clear();
            RequestOnlineLevels(0);
            OpenStage(MenuStage::OnlineLevels);
            return true;
        case 6:
            WebFileBridge::RequestLevelFile();
            return false;
#endif
        default:
            return false;
        }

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
    case MenuStage::CustomLevels:
        levelEditorManager.LoadLevel(selectedName);
        return false;

    case MenuStage::OnlineLevels:
        return SelectOnlineLevelEntry();

    case MenuStage::OnlineLevel:
        return SelectOnlineLevelAction();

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

    case MenuStage::CustomLevels:
        OpenStage(MenuStage::Root, 4);
        return true;

    case MenuStage::OnlineLevels:
        OpenStage(MenuStage::Root, 5);
        return true;

    case MenuStage::OnlineLevel:
        OpenStage(MenuStage::OnlineLevels, m_SelectedOnlineLevel + 1);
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
        entries = { "New Level", "Levels", "Bonus Areas", "Special Areas", "Custom Levels" };
#ifdef __EMSCRIPTEN__
        entries.emplace_back("Online Levels");
        entries.emplace_back("Load File");
#endif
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

    case MenuStage::CustomLevels:
        entries = LevelEditorManager::GetInstance().GetCustomLevelNames();
        SortAlphabetically(entries);
        break;

    case MenuStage::OnlineLevels:
        entries.emplace_back(m_IsSortedByLikes ? "Sort: Likes" : "Sort: Newest");
        for (const OnlineLevel& level : m_OnlineLevels)
            entries.push_back(level.name + " " + GetScoreText(level));

        if (m_IsWaitingForOnlineLevels)
            entries.push_back(LOADING_ENTRY);
        else if (m_HasMoreOnlineLevels)
            entries.push_back(MORE_LEVELS_ENTRY);
        else if (m_OnlineLevels.empty())
            entries.push_back(NO_LEVELS_ENTRY);
        break;

    case MenuStage::OnlineLevel:
    {
        const OnlineLevel& level = m_OnlineLevels[m_SelectedOnlineLevel];
        entries.emplace_back("Load");
        entries.push_back((level.myVote == 1 ? "Liked " : "Like ") + std::to_string(level.likes));
        entries.push_back((level.myVote == -1 ? "Disliked " : "Dislike ") + std::to_string(level.dislikes));
        if (IsOwnLevel(level))
            entries.emplace_back(m_IsConfirmingDelete ? "Confirm delete" : "Delete");
        break;
    }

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

    const LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();

    std::map<int, std::vector<std::string>> levelsByWorld;
    for (const std::string& mapName : levelEditorManager.GetMapNames(MapType::Level))
    {
        std::smatch match;
        if (levelEditorManager.IsCustomLevel(mapName) == false && std::regex_search(mapName, match, worldPattern))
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
        if (levelEditorManager.IsCustomLevel(mapName) == false && std::regex_search(mapName, worldPattern) == false)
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
    diji::TimerManager::GetInstance().ClearTimer(m_ScrollTimerHandle);

    for (const diji::GameObject* entryObject : m_LevelNameObjects)
        entryObject->Destroy();

    m_LevelNameObjects.clear();
    m_LevelData.clear();
    m_Panel->ClearTargets();
    m_Entries = entries;

    const float xPos = m_TransformCompPtr->GetWorldPosition().x + m_EditorData.loadMenuInitialSpacing;
    float yPos = m_TransformCompPtr->GetWorldPosition().y + m_EditorData.loadMenuInitialSpacing;

    const int rowCount = std::min(static_cast<int>(m_Entries.size()), m_EditorData.loadMenuMaxVisibleItems);
    for (int row = 0; row < rowCount; ++row)
    {
        yPos += m_EditorData.loadMenuItemSpacing;
        CreateMenuItem(xPos, yPos);
    }

    m_Panel->AddTarget(m_MenuArrow);
    m_SpecialMenuIndex = std::clamp(selectedIndex, 0, static_cast<int>(m_Entries.size()) - 1);
    m_ScrollOffset = 0;
    KeepSelectionVisible();
    RefreshRows();
}

void superMarioBros::LoadMenu::CreateMenuItem(const float xPos, const float yPos)
{
    const auto& levelNameObject = diji::SceneManager::GetInstance().AddGameObjectToCanvas("ZZ_LevelName", m_ItemTemplateUPtr.get(), sf::Vector2f{ xPos, yPos });
    m_LevelNameObjects.emplace_back(levelNameObject);
    m_Panel->AddTarget(levelNameObject);
}

void superMarioBros::LoadMenu::Step(const int delta, const bool canWrap)
{
    const int count = static_cast<int>(m_Entries.size());
    const int nextIndex = m_SpecialMenuIndex + delta;
    if (canWrap == false && (nextIndex < 0 || nextIndex >= count))
        return;

    m_SpecialMenuIndex = (nextIndex + count) % count;
    KeepSelectionVisible();
    RefreshRows();
}

int superMarioBros::LoadMenu::GetEntryRowCount() const
{
    const int count = static_cast<int>(m_Entries.size());
    return count <= m_EditorData.loadMenuMaxVisibleItems ? count : m_EditorData.loadMenuMaxVisibleItems - 1;
}

void superMarioBros::LoadMenu::KeepSelectionVisible()
{
    const int rowCount = GetEntryRowCount();
    if (m_SpecialMenuIndex < m_ScrollOffset)
        m_ScrollOffset = m_SpecialMenuIndex;
    else if (m_SpecialMenuIndex >= m_ScrollOffset + rowCount)
        m_ScrollOffset = m_SpecialMenuIndex - rowCount + 1;
}

void superMarioBros::LoadMenu::RefreshRows()
{
    const int rowCount = GetEntryRowCount();

    m_LevelData.clear();
    for (int row = 0; row < rowCount; ++row)
        m_LevelData.push_back(SetRowText(m_LevelNameObjects[row], m_Entries[m_ScrollOffset + row]));

    if (rowCount < static_cast<int>(m_LevelNameObjects.size()))
    {
        diji::GameObject* moreItemsRow = m_LevelNameObjects.back();
        const bool hasMoreItems = m_ScrollOffset + rowCount < static_cast<int>(m_Entries.size());
        moreItemsRow->SetActive(hasMoreItems);
        (void)SetRowText(moreItemsRow, m_EditorData.loadMenuMoreItemsText);
    }

    m_MenuArrow->SetObjectPosition(m_LevelData[m_SpecialMenuIndex - m_ScrollOffset].Position);
}

superMarioBros::LoadingLevelData superMarioBros::LoadMenu::SetRowText(diji::GameObject* row, const std::string& text) const
{
    auto& textComp = row->GetComponent<diji::TextComp>()->GetText();
    textComp.setString(text);

    const sf::FloatRect bounds = textComp.getGlobalBounds();
    const sf::Vector2f rowPosition = row->GetRootComponent()->GetWorldPosition();
    return LoadingLevelData{ .Position = sf::Vector2f{ rowPosition.x - bounds.size.x * 0.5f - m_EditorData.menuSelectorSpacing, rowPosition.y }, .Name = text };
}

void superMarioBros::LoadMenu::ImportLevelFile(const std::string& fileText)
{
    std::string importedLevelName;
    std::string error;
    try
    {
        error = LevelData::ImportLevelFile(fileText, importedLevelName);
    }
    catch (const std::exception&)
    {
        error = "Could not load the level file";
    }

    if (error.empty() == false)
    {
        ShowMessage(error);
        return;
    }

    LevelEditorManager& levelEditorManager = LevelEditorManager::GetInstance();
    levelEditorManager.ReloadMapList();
    levelEditorManager.LoadLevel(importedLevelName);
    ShowMessage("Loaded " + importedLevelName);
}

void superMarioBros::LoadMenu::RequestOnlineLevels(const int page)
{
#ifdef __EMSCRIPTEN__
    m_OnlineLevelsPage = page;
    m_IsWaitingForOnlineLevels = true;
    WebFileBridge::RequestOnlineLevels(page, m_IsSortedByLikes);
#endif
}

void superMarioBros::LoadMenu::ReloadOnlineLevels()
{
    m_OnlineLevels.clear();
    RequestOnlineLevels(0);
    ShowEntries(GetMenuEntries(), 0);
}

void superMarioBros::LoadMenu::HandleOnlineLevels(const bool isSuccess, const std::string& text)
{
    m_IsWaitingForOnlineLevels = false;

    const JSONLoader::json listData = isSuccess ? JSONLoader::json::parse(text, nullptr, false) : JSONLoader::json{};
    if (isSuccess && listData.is_object() && listData.contains("levels") && listData.at("levels").is_array())
    {
        for (const JSONLoader::json& level : listData.at("levels"))
        {
            if (level.contains("code") && level.at("code").is_string() && level.contains("name") && level.at("name").is_string())
            {
                const auto getNumber = [&level](const std::string& key)
                {
                    return level.contains(key) && level.at(key).is_number_integer() ? level.at(key).get<int>() : 0;
                };

                m_OnlineLevels.push_back(
                {
                    .code = level.at("code").get<std::string>(),
                    .name = level.at("name").get<std::string>(),
                    .likes = getNumber("likes"),
                    .dislikes = getNumber("dislikes"),
                    .myVote = getNumber("myVote")
                });
            }
        }

        m_HasMoreOnlineLevels = listData.value("hasMore", false);
    }
    else
    {
        m_HasMoreOnlineLevels = false;
        ShowMessage(isSuccess ? "Level server sent an invalid list" : text);
    }

    if (m_IsOpen && m_MenuStage == MenuStage::OnlineLevels)
        ShowEntries(GetMenuEntries(), m_SpecialMenuIndex);
}

bool superMarioBros::LoadMenu::SelectOnlineLevelEntry()
{
    if (m_SpecialMenuIndex == 0)
    {
        if (m_IsWaitingForOnlineLevels == false)
        {
            m_IsSortedByLikes = m_IsSortedByLikes == false;
            ReloadOnlineLevels();
        }
        return true;
    }

    const int levelIndex = m_SpecialMenuIndex - 1;
    if (levelIndex < static_cast<int>(m_OnlineLevels.size()))
    {
        m_SelectedOnlineLevel = levelIndex;
        m_IsConfirmingDelete = false;
        OpenStage(MenuStage::OnlineLevel);
        return true;
    }

    if (m_Entries[m_SpecialMenuIndex] == MORE_LEVELS_ENTRY)
    {
        RequestOnlineLevels(m_OnlineLevelsPage + 1);
        ShowEntries(GetMenuEntries(), m_SpecialMenuIndex);
    }

    return true;
}

bool superMarioBros::LoadMenu::SelectOnlineLevelAction()
{
    const OnlineLevel& level = m_OnlineLevels[m_SelectedOnlineLevel];
    const bool wasConfirmingDelete = m_IsConfirmingDelete;
    m_IsConfirmingDelete = false;

    switch (m_SpecialMenuIndex)
    {
    case 0:
#ifdef __EMSCRIPTEN__
        WebFileBridge::RequestOnlineLevel(level.code);
#endif
        ShowMessage("Downloading " + level.name);
        return false;

    case 1:
        VoteOnSelectedLevel(level.myVote == 1 ? 0 : 1);
        return true;

    case 2:
        VoteOnSelectedLevel(level.myVote == -1 ? 0 : -1);
        return true;

    case 3:
        if (wasConfirmingDelete)
            DeleteSelectedLevel();
        else
            m_IsConfirmingDelete = true;

        ShowEntries(GetMenuEntries(), m_SpecialMenuIndex);
        return true;

    default:
        return true;
    }
}

void superMarioBros::LoadMenu::DeleteSelectedLevel()
{
#ifdef __EMSCRIPTEN__
    const OnlineLevel& level = m_OnlineLevels[m_SelectedOnlineLevel];
    const std::optional<std::string> deleteKey = LevelData::GetUploadKey(level.code);
    if (m_IsWaitingForDelete || deleteKey.has_value() == false)
        return;

    m_IsWaitingForDelete = true;
    WebFileBridge::DeleteOnlineLevel(level.code, *deleteKey);
    ShowMessage("Deleting " + level.name + "...");
#endif
}

void superMarioBros::LoadMenu::HandleDelete(const bool isSuccess, const std::string& text)
{
    m_IsWaitingForDelete = false;
    if (isSuccess == false)
    {
        ShowMessage(text);
        return;
    }

    const JSONLoader::json deleteData = JSONLoader::json::parse(text, nullptr, false);
    if (deleteData.is_object() == false || deleteData.contains("deleted") == false || deleteData.at("deleted").is_string() == false)
    {
        ShowMessage("Level server sent an invalid reply");
        return;
    }

    const std::string code = deleteData.at("deleted").get<std::string>();
#ifdef __EMSCRIPTEN__
    LevelData::RemoveUploadKey(code);
#endif

    const auto levelIt = std::ranges::find(m_OnlineLevels, code, &OnlineLevel::code);
    if (levelIt == m_OnlineLevels.end())
        return;

    const int levelIndex = static_cast<int>(std::distance(m_OnlineLevels.begin(), levelIt));
    ShowMessage("Deleted " + levelIt->name);
    m_OnlineLevels.erase(levelIt);

    if (m_IsOpen && (m_MenuStage == MenuStage::OnlineLevel || m_MenuStage == MenuStage::OnlineLevels))
        OpenStage(MenuStage::OnlineLevels, levelIndex + 1);
}

bool superMarioBros::LoadMenu::IsOwnLevel(const OnlineLevel& level)
{
#ifdef __EMSCRIPTEN__
    return LevelData::GetUploadKey(level.code).has_value();
#else
    (void)level;
    return false;
#endif
}

void superMarioBros::LoadMenu::VoteOnSelectedLevel(const int vote)
{
    if (m_IsWaitingForVote)
        return;

    m_IsWaitingForVote = true;
#ifdef __EMSCRIPTEN__
    WebFileBridge::VoteOnLevel(m_OnlineLevels[m_SelectedOnlineLevel].code, vote);
#endif
}

void superMarioBros::LoadMenu::HandleVote(const bool isSuccess, const std::string& text)
{
    m_IsWaitingForVote = false;

    const JSONLoader::json voteData = isSuccess ? JSONLoader::json::parse(text, nullptr, false) : JSONLoader::json{};
    const bool isValid = voteData.is_object() && voteData.contains("code") && voteData.at("code").is_string()
        && voteData.contains("likes") && voteData.at("likes").is_number_integer()
        && voteData.contains("dislikes") && voteData.at("dislikes").is_number_integer()
        && voteData.contains("myVote") && voteData.at("myVote").is_number_integer();

    if (isSuccess == false || isValid == false)
    {
        ShowMessage(isSuccess ? "Level server sent an invalid vote" : text);
        return;
    }

    const std::string code = voteData.at("code").get<std::string>();
    const auto levelIt = std::ranges::find(m_OnlineLevels, code, &OnlineLevel::code);
    if (levelIt == m_OnlineLevels.end())
        return;

    levelIt->likes = voteData.at("likes").get<int>();
    levelIt->dislikes = voteData.at("dislikes").get<int>();
    levelIt->myVote = voteData.at("myVote").get<int>();

    if (m_IsOpen && (m_MenuStage == MenuStage::OnlineLevel || m_MenuStage == MenuStage::OnlineLevels))
        ShowEntries(GetMenuEntries(), m_SpecialMenuIndex);
}

std::string superMarioBros::LoadMenu::GetScoreText(const OnlineLevel& level)
{
    const int score = level.likes - level.dislikes;
    return score > 0 ? "+" + std::to_string(score) : std::to_string(score);
}

void superMarioBros::LoadMenu::ShowMessage(const std::string& message)
{
    m_MessageText->GetComponent<diji::TextComp>()->GetText().setString(message);
    m_MessageText->SetActive(true);

    diji::TimerManager::GetInstance().ClearTimer(m_MessageTimerHandle);
    m_MessageTimerHandle = diji::TimerManager::GetInstance().SetTimer(this, [this]()
    {
        m_MessageText->SetActive(false);
    }, m_EditorData.errorMessageDuration);
}
