#pragma once
#include "Engine/Components/Component.h"
#include "../../../Singletons/GameData.h"

#include <memory>
#include <string>
#include <vector>

namespace onScreenKeyboard
{
    class OnScreenKey;

    class OnScreenKeyboardManager final : public diji::Component
    {
    public:
        explicit OnScreenKeyboardManager(diji::GameObject* ownerPtr) : Component{ ownerPtr } {}
        ~OnScreenKeyboardManager() noexcept override = default;

        void Init() override;
        void OnEnable() override {}
        void Start() override {}
        
        void Update() override {}
        void FixedUpdate() override {}
        void LateUpdate() override {}

        void OnDisable() override {}
        void OnDestroy() override {}

        void Move(const sf::Vector2f& direction);
        [[nodiscard]] char ConfirmSelection();

        // void Backspace();
        void Toggle() const;
        [[nodiscard]] const diji::GameObject* GetKeyboardObject() const { return m_KeyboardRef; }

        static constexpr char KEY_BACKSPACE = '\b';
        static constexpr char KEY_ENTER = '\r';

    private:
        std::unique_ptr<diji::GameObject> m_KeyTemplateUPtr = nullptr;
        diji::GameObject* m_KeyboardRef = nullptr;
        diji::GameObject* m_Selector = nullptr;
        const OnScreenKey* m_CurrentKeyPtr = nullptr;
        // std::string m_CurrentText;
        // initial repeat delay: 180ms
        // repeat interval: 70ms
        using KeyboardLayout = std::vector<std::vector<char>>;
        using KeyGrid = std::vector<std::vector<OnScreenKey*>>;
        KeyGrid m_KeyboardGrid;// not needed?

        const superMarioBros::EditorData& m_EditorData = superMarioBros::GameData::GetInstance().GetEditorData();
        
        static constexpr char KEY_NONE = '\0';
        static constexpr char KEY_SHIFT = '\1';
        static constexpr char KEY_SYMBOLS = '\2';
        static constexpr char KEY_SPACE = ' ';

        bool m_IsUpperCase = true;
        bool m_IsSymbolPage = false;

        const KeyboardLayout m_LetterLayout =
        {
            { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' },
            { 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P' },
            { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L' },
            { KEY_SHIFT, 'Z', 'X', 'C', 'V', 'B', 'N', 'M', KEY_BACKSPACE },
            { KEY_SYMBOLS, KEY_SPACE, KEY_ENTER },
        };

        const KeyboardLayout m_SymbolLayout =
        {
            { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' },
            { '-', '_', '.', ',', '!', '\'', '(', ')', '&', '+' },
            { '=', '#', '@', '$', '%', '^', '~', ';', '`' },
            { KEY_SHIFT, '[', ']', '{', '}', KEY_NONE, KEY_NONE, KEY_NONE, KEY_BACKSPACE },
            { KEY_SYMBOLS, KEY_SPACE, KEY_ENTER },
        };

        void CreateItemTemplate();
        KeyGrid BuildKeyboard();
        void ApplyLayout() const;
        [[nodiscard]] std::string GetKeyLabel(char key) const;

        void LinkNeighbours() const;
        void LinkHorizontal() const;
        void LinkVertical() const;
        OnScreenKey* FindVerticalCandidate(int startRow, int direction, const sf::Vector2f& origin) const;
        OnScreenKey* FindBestByPosition(const std::vector<OnScreenKey*>& row, const sf::Vector2f& origin) const;

        static int Wrap(const int num, const int max) { return (num + max) % max; }
    };
}
