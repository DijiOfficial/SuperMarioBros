#pragma once
#include "MenuItem.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace diji
{
    class Panel;
    class Transform;
}

namespace superMarioBros
{
    class LoadMenu final : public MenuItem
    {
    public:
        using MenuItem::MenuItem;

        void Init() override;
        void Start() override;
        void Update() override;

        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override;
        void Move(const sf::Vector2f& direction, bool isStart) override;
        [[nodiscard]] bool Select() override;
        [[nodiscard]] bool Return() override;

    private:
        enum class MenuStage : std::uint8_t
        {
            Root,
            Levels,
            World,
            BonusAreas,
            SpecialAreas,
            CustomLevels,
            OnlineLevels,
            OnlineLevel,
            WarpType,
            WarpMap,
            WarpLevel
        };

        inline static const std::string RETURN_ENTRY = "Return";
        inline static const std::string LOADING_ENTRY = "Loading...";
        inline static const std::string MORE_LEVELS_ENTRY = "More levels";
        inline static const std::string NO_LEVELS_ENTRY = "No levels yet";

        struct OnlineLevel
        {
            std::string code;
            std::string name;
            int likes = 0;
            int dislikes = 0;
            int myVote = 0;
        };

        diji::Transform*  m_TransformCompPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        std::vector<diji::GameObject*> m_LevelNameObjects;
        diji::Panel* m_Panel = nullptr;
        std::vector<LoadingLevelData> m_LevelData;
        std::vector<std::string> m_Entries;
        std::vector<OnlineLevel> m_OnlineLevels;
        diji::GameObject* m_MessageText = nullptr;
        diji::TimerManager::TimerHandle m_ScrollTimerHandle = 0;
        diji::TimerManager::TimerHandle m_MessageTimerHandle = 0;

        int m_SpecialMenuIndex = 0;
        int m_ScrollOffset = 0;
        int m_OnlineLevelsPage = 0;
        int m_SelectedOnlineLevel = 0;
        bool m_HasMoreOnlineLevels = false;
        bool m_IsWaitingForOnlineLevels = false;
        bool m_IsWaitingForVote = false;
        bool m_IsSortedByLikes = false;
        bool m_IsConfirmingDelete = false;
        bool m_IsWaitingForDelete = false;
        bool m_IsOpen = false;
        int m_SelectedWorld = 0;
        MenuStage m_MenuStage = MenuStage::Root;

        [[nodiscard]] bool GoBack();
        void OpenStage(MenuStage stage, int selectedIndex = 0);
        [[nodiscard]] std::vector<std::string> GetMenuEntries() const;
        [[nodiscard]] static std::map<int, std::vector<std::string>> GetLevelsByWorld();
        [[nodiscard]] static std::vector<std::string> GetSpecialAreas();
        [[nodiscard]] static bool IsBonusAreaWarp();
        static void SortAlphabetically(std::vector<std::string>& names);
        void ShowEntries(const std::vector<std::string>& entries, int selectedIndex);
        void CreateMenuItem(float xPos, float yPos);
        void Step(int delta, bool canWrap);
        [[nodiscard]] int GetEntryRowCount() const;
        void KeepSelectionVisible();
        void RefreshRows();
        [[nodiscard]] LoadingLevelData SetRowText(diji::GameObject* row, const std::string& text) const;
        void ImportLevelFile(const std::string& fileText);
        void RequestOnlineLevels(int page);
        void ReloadOnlineLevels();
        void HandleOnlineLevels(bool isSuccess, const std::string& text);
        [[nodiscard]] bool SelectOnlineLevelEntry();
        [[nodiscard]] bool SelectOnlineLevelAction();
        void VoteOnSelectedLevel(int vote);
        void HandleVote(bool isSuccess, const std::string& text);
        void DeleteSelectedLevel();
        void HandleDelete(bool isSuccess, const std::string& text);
        [[nodiscard]] static bool IsOwnLevel(const OnlineLevel& level);
        [[nodiscard]] static std::string GetScoreText(const OnlineLevel& level);
        void ShowMessage(const std::string& message);
    };
}
