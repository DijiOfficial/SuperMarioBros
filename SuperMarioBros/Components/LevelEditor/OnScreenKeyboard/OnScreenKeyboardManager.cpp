#include "OnScreenKeyboardManager.h"

#include "Engine/Components/Render.h"
#include "Engine/Components/TextComp.h"
#include "Engine/Components/TextureComp.h"
#include "Engine/Core/GameObject.h"
#include "Engine/Singleton/Helpers.h"
#include "Engine/Singleton/SceneManager.h"
#include "OnScreenKey.h"

#include <cctype>

void onScreenKeyboard::OnScreenKeyboardManager::Init()
{
    CreateItemTemplate();
    m_KeyboardGrid = BuildKeyboard();
    ApplyLayout();
    LinkNeighbours();

    m_CurrentKeyPtr = m_KeyboardGrid[0][0];

    auto selection = std::make_unique<diji::GameObject>();
    const float renderRatio = (static_cast<float>(window::g_window_ptr->getSize().y) / 1080.0f) * 0.5f;
    selection->AddComponent<diji::TextureComp>("graphics/squareWhiteSmaller50.png");
    selection->AddComponent<diji::Render>(renderRatio);
    
    m_Selector = diji::SceneManager::GetInstance().AddGameObjectToCanvas("Z_UI_Selection2", std::move(selection), sf::Vector2f{ 0, 0 });
    m_Selector->AttachToObject(m_KeyboardRef, false);
    m_Selector->SetObjectPosition(m_CurrentKeyPtr->GetOwner()->GetObjectPosition());

    m_KeyboardRef->SetActive(false);
}

void onScreenKeyboard::OnScreenKeyboardManager::Move(const sf::Vector2f& direction) //todo add continous move
{
    if (direction.x > 0.0f)
    {
        m_CurrentKeyPtr = m_CurrentKeyPtr->GetNeighbour(OnScreenKey::Direction::Right);
    }
    else if (direction.x < 0.0f)
    {
        m_CurrentKeyPtr = m_CurrentKeyPtr->GetNeighbour(OnScreenKey::Direction::Left);
    }
    else if (direction.y > 0.0f)
    {
        m_CurrentKeyPtr = m_CurrentKeyPtr->GetNeighbour(OnScreenKey::Direction::Down);
    }
    else if (direction.y < 0.0f)
    {
        m_CurrentKeyPtr = m_CurrentKeyPtr->GetNeighbour(OnScreenKey::Direction::Up);
    }

    m_Selector->SetObjectPosition(m_CurrentKeyPtr->GetOwner()->GetObjectPosition());
}

char onScreenKeyboard::OnScreenKeyboardManager::ConfirmSelection()
{
    const char key = m_CurrentKeyPtr->PressKey();
    if (key == KEY_SHIFT)
    {
        m_IsUpperCase = m_IsUpperCase == false;
        ApplyLayout();
        return KEY_NONE;
    }

    if (key == KEY_SYMBOLS)
    {
        m_IsSymbolPage = m_IsSymbolPage == false;
        ApplyLayout();
        return KEY_NONE;
    }

    return key;
}

void onScreenKeyboard::OnScreenKeyboardManager::ApplyLayout() const
{
    const KeyboardLayout& layout = m_IsSymbolPage ? m_SymbolLayout : m_LetterLayout;
    for (size_t y = 0; y < m_KeyboardGrid.size(); ++y)
    {
        for (size_t x = 0; x < m_KeyboardGrid[y].size(); ++x)
        {
            char key = layout[y][x];
            if (m_IsUpperCase == false)
                key = static_cast<char>(std::tolower(static_cast<unsigned char>(key)));

            const bool isSpecialKey = key == KEY_SHIFT || key == KEY_SYMBOLS || key == KEY_SPACE || key == KEY_BACKSPACE || key == KEY_ENTER;
            m_KeyboardGrid[y][x]->SetKey(key, GetKeyLabel(key), isSpecialKey ? m_EditorData.keyboardSpecialKeyTextSize : m_EditorData.keyboardKeyTextSize);
        }
    }
}

std::string onScreenKeyboard::OnScreenKeyboardManager::GetKeyLabel(const char key) const
{
    switch (key)
    {
    case KEY_NONE:
        return {};
    case KEY_SHIFT:
        return m_IsUpperCase ? "abc" : "ABC";
    case KEY_SYMBOLS:
        return m_IsSymbolPage ? "ABC" : "#+=";
    case KEY_SPACE:
        return "SPC";
    case KEY_BACKSPACE:
        return "DEL";
    case KEY_ENTER:
        return "OK";
    default:
        return std::string(1, key);  // NOLINT(modernize-return-braced-init-list) // can't use braced init list here because it will be interpreted as a string when I want chars   
    }
}

void onScreenKeyboard::OnScreenKeyboardManager::Toggle() const
{
    m_KeyboardRef->SetActive(!m_KeyboardRef->IsActive());
}

void onScreenKeyboard::OnScreenKeyboardManager::CreateItemTemplate()
{
    m_KeyTemplateUPtr = std::make_unique<diji::GameObject>();
    m_KeyTemplateUPtr->AddComponent<diji::Render>();  // todo add render template
    m_KeyTemplateUPtr->AddComponent<diji::TextComp>("A", "fonts/PressStart2P-vaV7.ttf", sf::Color::White, true);
    m_KeyTemplateUPtr->AddComponent<OnScreenKey>();
}

onScreenKeyboard::OnScreenKeyboardManager::KeyGrid onScreenKeyboard::OnScreenKeyboardManager::BuildKeyboard()
{
    const auto& sceneManager = diji::SceneManager::GetInstance();
    m_KeyboardRef = sceneManager.AddGameObjectToCanvas("Z_OnScreenKeyboardObject", std::make_unique<diji::GameObject>(), sf::Vector2f{ window::VIEWPORT.x * 0.5f, window::VIEWPORT.y * 0.5f }); // todo: should be camera space

    KeyGrid grid;
    grid.resize(m_LetterLayout.size());

    const size_t maxColumns = std::ranges::max(m_LetterLayout, {}, &std::ranges::range_value_t<decltype(m_LetterLayout)>::size).size();
    const float maxRowWidth = (maxColumns * m_EditorData.keyboardKeySize.x) + ((maxColumns - 1) * m_EditorData.keyboardKeySpacing.x);

    for(size_t y = 0; y < m_LetterLayout.size(); y++)
    {
        const auto& layoutRow = m_LetterLayout[y];
        const float currentRowWidth = (layoutRow.size() * m_EditorData.keyboardKeySize.x) + ((layoutRow.size() - 1) * m_EditorData.keyboardKeySpacing.x);
        const float rowOffsetX = (maxRowWidth - currentRowWidth) * 0.5f - (maxRowWidth - m_EditorData.keyboardKeySize.x) * 0.5f;

        grid[y].resize(layoutRow.size());
        for(size_t x = 0; x < layoutRow.size(); x++)
        {
            const sf::Vector2f position =
            {
                m_EditorData.keyboardStartPosition.x + rowOffsetX + x * (m_EditorData.keyboardKeySize.x + m_EditorData.keyboardKeySpacing.x),
                m_EditorData.keyboardStartPosition.y + y * (m_EditorData.keyboardKeySize.y + m_EditorData.keyboardKeySpacing.y)
            };

            const auto& key = sceneManager.AddGameObjectToCanvas("A_OnScreenKeyboardKey", m_KeyTemplateUPtr.get(), position);

            grid[y][x] = key->GetComponent<OnScreenKey>();
            key->AttachToObject(m_KeyboardRef, false);
        }
    }

    return grid;
}

void onScreenKeyboard::OnScreenKeyboardManager::LinkNeighbours() const
{
    LinkHorizontal();
    LinkVertical();
}

void onScreenKeyboard::OnScreenKeyboardManager::LinkHorizontal() const
{
    for (const auto& row : m_KeyboardGrid)
    {
        const int size = static_cast<int>(row.size());
        if (size == 0)
            continue;

        for (int i = 0; i < size; ++i)
        {
            OnScreenKey* key = row[i];

            key->SetNeighbour(OnScreenKey::Direction::Left, row[Wrap(i - 1, size)]);
            key->SetNeighbour(OnScreenKey::Direction::Right, row[Wrap(i + 1, size)]);
        }
    }
}

void onScreenKeyboard::OnScreenKeyboardManager::LinkVertical() const
{
    const int rows = static_cast<int>(m_KeyboardGrid.size());
    if (rows == 0)
        return;

    for (int y = 0; y < rows; ++y)
    {
        const auto& row = m_KeyboardGrid[y];
        if (row.empty())
            continue;

        for (int x = 0; x < static_cast<int>(row.size()); ++x)
        {
            OnScreenKey* key = row[x];

            sf::Vector2f origin = key->GetOwner()->GetObjectPosition();

            const OnScreenKey* up = FindVerticalCandidate(y, -1, origin);
            const OnScreenKey* down = FindVerticalCandidate(y, +1, origin);

            key->SetNeighbour(OnScreenKey::Direction::Up, up);
            key->SetNeighbour(OnScreenKey::Direction::Down, down);
        }
    }
}

onScreenKeyboard::OnScreenKey* onScreenKeyboard::OnScreenKeyboardManager::FindVerticalCandidate(const int startRow, const int direction, const sf::Vector2f& origin) const
{
    const int rows = static_cast<int>(m_KeyboardGrid.size());

    for (int step = 1; step <= rows; ++step)
    {
        const int y = Wrap(startRow + step * direction, rows);

        const auto& row = m_KeyboardGrid[y];
        if (row.empty())
            continue;

        if (OnScreenKey* candidate = FindBestByPosition(row, origin))
            return candidate;
    }

    return nullptr;
}

onScreenKeyboard::OnScreenKey* onScreenKeyboard::OnScreenKeyboardManager::FindBestByPosition(const std::vector<OnScreenKey*>& row, const sf::Vector2f& origin) const
{
    const auto it = std::ranges::min_element(row,{},
        [&](const OnScreenKey* key)
        {
            const auto* owner = key->GetOwner();
            const sf::Vector2f& pos = owner->GetObjectPosition();
            return diji::Helpers::DistanceSquared(pos, origin);
        }
    );

    return (it != row.end()) ? *it : nullptr;
}