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
            WarpType,
            WarpMap,
            WarpLevel
        };

        inline static const std::string RETURN_ENTRY = "Return";

        diji::Transform*  m_TransformCompPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        std::vector<diji::GameObject*> m_LevelNameObjects;
        diji::Panel* m_Panel = nullptr;
        std::vector<LoadingLevelData> m_LevelData;

        int m_SpecialMenuIndex = 0;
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
        void CreateMenuItem(const std::string& levelName, float xPos, float yPos);
    };
}
