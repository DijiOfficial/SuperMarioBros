#pragma once
#include "MenuItem.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace diji
{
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
        //todo: listen to save level to update level names data
        
        [[nodiscard]] bool ActivateMenu() override;
        void CloseMenu() override;
        void Move(const sf::Vector2f& direction, bool isStart) override;
        [[nodiscard]] bool Select() override;
        [[nodiscard]] bool Return() override;
        void AddNewName(const std::string& newLevelName);

    private:
        diji::Transform*  m_TransformCompPtr = nullptr;
        std::unique_ptr<diji::GameObject> m_ItemTemplateUPtr = nullptr;
        std::vector<std::string> m_LevelNames;
        std::vector<diji::GameObject*> m_LevelNameObjects;
        std::vector<LoadingLevelData> m_LevelData;

        enum class WarpTargetStage : std::uint8_t
        {
            None,
            ChoosingType,
            ChoosingMap,
            ChoosingLevel
        };

        int m_SpecialMenuIndex = 0;
        WarpTargetStage m_WarpTargetStage = WarpTargetStage::None;

        [[nodiscard]] std::vector<std::string> GetMenuEntries() const;
        void ShowEntries(const std::vector<std::string>& entries);
        void CreateMenuItem(const std::string& levelName, float xPos, float yPos);
    };
}
