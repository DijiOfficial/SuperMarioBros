#include "WebPlatform.hpp"

#include <SFML/System/Sleep.hpp>
#include <SFML/System/String.hpp>
#include <SFML/System/Utf.hpp>
#include <SFML/Window/ContextSettings.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/GlResource.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <SFML/Window/Window.hpp>
#include <SFML/Window/WindowBase.hpp>

#include <SDL2/SDL.h>
#include <emscripten/html5.h>

#include <cstring>
#include <deque>
#include <iostream>
#include <optional>
#include <vector>

namespace sf::priv
{
    class WindowImpl
    {
    };

    class GlContext
    {
    };
}

namespace
{
    SDL_Window* g_SdlWindow = nullptr;
    SDL_GLContext g_GlContext = nullptr;
    bool g_IsOpen = false;
    bool g_KeyRepeatEnabled = true;
    std::deque<sf::Event> g_PendingEvents;

    using Scan = sf::Keyboard::Scancode;
    using Key = sf::Keyboard::Key;

    Scan ToScancode(const SDL_Scancode code)
    {
        if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z)
            return static_cast<Scan>(static_cast<int>(Scan::A) + (code - SDL_SCANCODE_A));

        if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_0)
            return static_cast<Scan>(static_cast<int>(Scan::Num1) + (code - SDL_SCANCODE_1));

        if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12)
            return static_cast<Scan>(static_cast<int>(Scan::F1) + (code - SDL_SCANCODE_F1));

        if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_0)
            return static_cast<Scan>(static_cast<int>(Scan::Numpad1) + (code - SDL_SCANCODE_KP_1));

        switch (code)
        {
        case SDL_SCANCODE_RETURN: return Scan::Enter;
        case SDL_SCANCODE_ESCAPE: return Scan::Escape;
        case SDL_SCANCODE_BACKSPACE: return Scan::Backspace;
        case SDL_SCANCODE_TAB: return Scan::Tab;
        case SDL_SCANCODE_SPACE: return Scan::Space;
        case SDL_SCANCODE_MINUS: return Scan::Hyphen;
        case SDL_SCANCODE_EQUALS: return Scan::Equal;
        case SDL_SCANCODE_LEFTBRACKET: return Scan::LBracket;
        case SDL_SCANCODE_RIGHTBRACKET: return Scan::RBracket;
        case SDL_SCANCODE_BACKSLASH: return Scan::Backslash;
        case SDL_SCANCODE_NONUSHASH: return Scan::Backslash;
        case SDL_SCANCODE_SEMICOLON: return Scan::Semicolon;
        case SDL_SCANCODE_APOSTROPHE: return Scan::Apostrophe;
        case SDL_SCANCODE_GRAVE: return Scan::Grave;
        case SDL_SCANCODE_COMMA: return Scan::Comma;
        case SDL_SCANCODE_PERIOD: return Scan::Period;
        case SDL_SCANCODE_SLASH: return Scan::Slash;
        case SDL_SCANCODE_CAPSLOCK: return Scan::CapsLock;
        case SDL_SCANCODE_PRINTSCREEN: return Scan::PrintScreen;
        case SDL_SCANCODE_SCROLLLOCK: return Scan::ScrollLock;
        case SDL_SCANCODE_PAUSE: return Scan::Pause;
        case SDL_SCANCODE_INSERT: return Scan::Insert;
        case SDL_SCANCODE_HOME: return Scan::Home;
        case SDL_SCANCODE_PAGEUP: return Scan::PageUp;
        case SDL_SCANCODE_DELETE: return Scan::Delete;
        case SDL_SCANCODE_END: return Scan::End;
        case SDL_SCANCODE_PAGEDOWN: return Scan::PageDown;
        case SDL_SCANCODE_RIGHT: return Scan::Right;
        case SDL_SCANCODE_LEFT: return Scan::Left;
        case SDL_SCANCODE_DOWN: return Scan::Down;
        case SDL_SCANCODE_UP: return Scan::Up;
        case SDL_SCANCODE_NUMLOCKCLEAR: return Scan::NumLock;
        case SDL_SCANCODE_KP_DIVIDE: return Scan::NumpadDivide;
        case SDL_SCANCODE_KP_MULTIPLY: return Scan::NumpadMultiply;
        case SDL_SCANCODE_KP_MINUS: return Scan::NumpadMinus;
        case SDL_SCANCODE_KP_PLUS: return Scan::NumpadPlus;
        case SDL_SCANCODE_KP_EQUALS: return Scan::NumpadEqual;
        case SDL_SCANCODE_KP_ENTER: return Scan::NumpadEnter;
        case SDL_SCANCODE_KP_PERIOD: return Scan::NumpadDecimal;
        case SDL_SCANCODE_NONUSBACKSLASH: return Scan::NonUsBackslash;
        case SDL_SCANCODE_APPLICATION: return Scan::Application;
        case SDL_SCANCODE_LCTRL: return Scan::LControl;
        case SDL_SCANCODE_LSHIFT: return Scan::LShift;
        case SDL_SCANCODE_LALT: return Scan::LAlt;
        case SDL_SCANCODE_LGUI: return Scan::LSystem;
        case SDL_SCANCODE_RCTRL: return Scan::RControl;
        case SDL_SCANCODE_RSHIFT: return Scan::RShift;
        case SDL_SCANCODE_RALT: return Scan::RAlt;
        case SDL_SCANCODE_RGUI: return Scan::RSystem;
        default: return Scan::Unknown;
        }
    }

    Key ToKey(const SDL_Keycode key)
    {
        if (key >= SDLK_a && key <= SDLK_z)
            return static_cast<Key>(static_cast<int>(Key::A) + (key - SDLK_a));

        if (key >= SDLK_0 && key <= SDLK_9)
            return static_cast<Key>(static_cast<int>(Key::Num0) + (key - SDLK_0));

        if (key >= SDLK_F1 && key <= SDLK_F12)
            return static_cast<Key>(static_cast<int>(Key::F1) + (key - SDLK_F1));

        if (key >= SDLK_KP_1 && key <= SDLK_KP_9)
            return static_cast<Key>(static_cast<int>(Key::Numpad1) + (key - SDLK_KP_1));

        switch (key)
        {
        case SDLK_ESCAPE: return Key::Escape;
        case SDLK_LCTRL: return Key::LControl;
        case SDLK_LSHIFT: return Key::LShift;
        case SDLK_LALT: return Key::LAlt;
        case SDLK_LGUI: return Key::LSystem;
        case SDLK_RCTRL: return Key::RControl;
        case SDLK_RSHIFT: return Key::RShift;
        case SDLK_RALT: return Key::RAlt;
        case SDLK_RGUI: return Key::RSystem;
        case SDLK_APPLICATION: return Key::Menu;
        case SDLK_LEFTBRACKET: return Key::LBracket;
        case SDLK_RIGHTBRACKET: return Key::RBracket;
        case SDLK_SEMICOLON: return Key::Semicolon;
        case SDLK_COMMA: return Key::Comma;
        case SDLK_PERIOD: return Key::Period;
        case SDLK_QUOTE: return Key::Apostrophe;
        case SDLK_SLASH: return Key::Slash;
        case SDLK_BACKSLASH: return Key::Backslash;
        case SDLK_BACKQUOTE: return Key::Grave;
        case SDLK_EQUALS: return Key::Equal;
        case SDLK_MINUS: return Key::Hyphen;
        case SDLK_SPACE: return Key::Space;
        case SDLK_RETURN: return Key::Enter;
        case SDLK_BACKSPACE: return Key::Backspace;
        case SDLK_TAB: return Key::Tab;
        case SDLK_PAGEUP: return Key::PageUp;
        case SDLK_PAGEDOWN: return Key::PageDown;
        case SDLK_END: return Key::End;
        case SDLK_HOME: return Key::Home;
        case SDLK_INSERT: return Key::Insert;
        case SDLK_DELETE: return Key::Delete;
        case SDLK_KP_PLUS: return Key::Add;
        case SDLK_KP_MINUS: return Key::Subtract;
        case SDLK_KP_MULTIPLY: return Key::Multiply;
        case SDLK_KP_DIVIDE: return Key::Divide;
        case SDLK_LEFT: return Key::Left;
        case SDLK_RIGHT: return Key::Right;
        case SDLK_UP: return Key::Up;
        case SDLK_DOWN: return Key::Down;
        case SDLK_KP_0: return Key::Numpad0;
        case SDLK_PAUSE: return Key::Pause;
        default: return Key::Unknown;
        }
    }

    std::optional<sf::Mouse::Button> ToMouseButton(const Uint8 button)
    {
        switch (button)
        {
        case SDL_BUTTON_LEFT: return sf::Mouse::Button::Left;
        case SDL_BUTTON_RIGHT: return sf::Mouse::Button::Right;
        case SDL_BUTTON_MIDDLE: return sf::Mouse::Button::Middle;
        case SDL_BUTTON_X1: return sf::Mouse::Button::Extra1;
        case SDL_BUTTON_X2: return sf::Mouse::Button::Extra2;
        default: return std::nullopt;
        }
    }

    template <typename TKeyEvent>
    TKeyEvent MakeKeyEvent(const SDL_KeyboardEvent& key)
    {
        const Uint16 mod = key.keysym.mod;
        return TKeyEvent
        {
            .code = ToKey(key.keysym.sym),
            .scancode = ToScancode(key.keysym.scancode),
            .alt = (mod & KMOD_ALT) != 0,
            .control = (mod & KMOD_CTRL) != 0,
            .shift = (mod & KMOD_SHIFT) != 0,
            .system = (mod & KMOD_GUI) != 0
        };
    }

    void QueueSdlEvent(const SDL_Event& sdlEvent)
    {
        switch (sdlEvent.type)
        {
        case SDL_KEYDOWN:
            if (sdlEvent.key.repeat != 0 && g_KeyRepeatEnabled == false)
                break;

            g_PendingEvents.emplace_back(MakeKeyEvent<sf::Event::KeyPressed>(sdlEvent.key));

            // SFML on Windows also sends these as text, the editor's text input relies on it
            if (sdlEvent.key.keysym.scancode == SDL_SCANCODE_RETURN || sdlEvent.key.keysym.scancode == SDL_SCANCODE_KP_ENTER)
                g_PendingEvents.emplace_back(sf::Event::TextEntered{ .unicode = U'\r' });
            else if (sdlEvent.key.keysym.scancode == SDL_SCANCODE_BACKSPACE)
                g_PendingEvents.emplace_back(sf::Event::TextEntered{ .unicode = U'\b' });
            break;

        case SDL_KEYUP:
            g_PendingEvents.emplace_back(MakeKeyEvent<sf::Event::KeyReleased>(sdlEvent.key));
            break;

        case SDL_TEXTINPUT:
        {
            const char* begin = sdlEvent.text.text;
            const char* end = begin + std::strlen(begin);
            while (begin < end)
            {
                char32_t codepoint = 0;
                begin = sf::Utf8::decode(begin, end, codepoint);
                g_PendingEvents.emplace_back(sf::Event::TextEntered{ .unicode = codepoint });
            }
            break;
        }

        case SDL_MOUSEMOTION:
            g_PendingEvents.emplace_back(sf::Event::MouseMoved{ .position = { sdlEvent.motion.x, sdlEvent.motion.y } });
            break;

        case SDL_MOUSEBUTTONDOWN:
            if (const auto button = ToMouseButton(sdlEvent.button.button))
                g_PendingEvents.emplace_back(sf::Event::MouseButtonPressed{ .button = *button, .position = { sdlEvent.button.x, sdlEvent.button.y } });
            break;

        case SDL_MOUSEBUTTONUP:
            if (const auto button = ToMouseButton(sdlEvent.button.button))
                g_PendingEvents.emplace_back(sf::Event::MouseButtonReleased{ .button = *button, .position = { sdlEvent.button.x, sdlEvent.button.y } });
            break;

        case SDL_MOUSEWHEEL:
        {
            int x = 0;
            int y = 0;
            SDL_GetMouseState(&x, &y);
            g_PendingEvents.emplace_back(sf::Event::MouseWheelScrolled{ .wheel = sf::Mouse::Wheel::Vertical, .delta = sdlEvent.wheel.preciseY, .position = { x, y } });
            break;
        }

        case SDL_WINDOWEVENT:
            if (sdlEvent.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
                g_PendingEvents.emplace_back(sf::Event::Resized{ .size = { static_cast<unsigned int>(sdlEvent.window.data1), static_cast<unsigned int>(sdlEvent.window.data2) } });
            else if (sdlEvent.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                g_PendingEvents.emplace_back(sf::Event::FocusGained{});
            else if (sdlEvent.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
                g_PendingEvents.emplace_back(sf::Event::FocusLost{});
            break;

        // SDL_QUIT is ignored on purpose, the game can't close a browser tab
        default:
            break;
        }
    }

    bool OpenSdlWindow(const sf::VideoMode mode, const bool createGlContext)
    {
        if (SDL_WasInit(SDL_INIT_VIDEO) == 0 && SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0)
        {
            std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
            return false;
        }

        if (g_SdlWindow == nullptr)
        {
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
            SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
            SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
            SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 0);

            // no title so the web page keeps its own
            g_SdlWindow = SDL_CreateWindow(nullptr, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, static_cast<int>(mode.size.x), static_cast<int>(mode.size.y), SDL_WINDOW_OPENGL);
            if (g_SdlWindow == nullptr)
            {
                std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << '\n';
                return false;
            }
        }
        else
        {
            SDL_SetWindowSize(g_SdlWindow, static_cast<int>(mode.size.x), static_cast<int>(mode.size.y));
        }

        if (createGlContext && g_GlContext == nullptr)
        {
            g_GlContext = SDL_GL_CreateContext(g_SdlWindow);
            if (g_GlContext == nullptr)
            {
                std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << '\n';
                return false;
            }
            SDL_GL_MakeCurrent(g_SdlWindow, g_GlContext);
        }

        SDL_StartTextInput();
        g_IsOpen = true;
        return true;
    }
}

// ---------------------------------------------------------------- System

void sf::sleep(Time)
{
}

// ---------------------------------------------------------------- GlResource

sf::GlResource::GlResource() = default;

void sf::GlResource::registerUnsharedGlObject(std::shared_ptr<void>)
{
}

void sf::GlResource::unregisterUnsharedGlObject(std::shared_ptr<void>)
{
}

sf::GlResource::TransientContextLock::TransientContextLock() = default;

sf::GlResource::TransientContextLock::~TransientContextLock() = default;

// ---------------------------------------------------------------- VideoMode

sf::VideoMode::VideoMode(const Vector2u modeSize, const unsigned int modeBitsPerPixel)
    : size{ modeSize }
    , bitsPerPixel{ modeBitsPerPixel }
{
}

sf::VideoMode sf::VideoMode::getDesktopMode()
{
    // the canvas size set by the web page acts as the screen
    int width = 0;
    int height = 0;
    if (emscripten_get_canvas_element_size("#canvas", &width, &height) != EMSCRIPTEN_RESULT_SUCCESS || width <= 0 || height <= 0)
    {
        width = 1920;
        height = 1080;
    }

    return VideoMode{ { static_cast<unsigned int>(width), static_cast<unsigned int>(height) } };
}

const std::vector<sf::VideoMode>& sf::VideoMode::getFullscreenModes()
{
    static const std::vector<VideoMode> modes{ getDesktopMode() };
    return modes;
}

bool sf::VideoMode::isValid() const
{
    return size.x > 0 && size.y > 0;
}

bool sf::operator==(const VideoMode& left, const VideoMode& right)
{
    return left.size == right.size && left.bitsPerPixel == right.bitsPerPixel;
}

bool sf::operator!=(const VideoMode& left, const VideoMode& right)
{
    return (left == right) == false;
}

bool sf::operator<(const VideoMode& left, const VideoMode& right)
{
    if (left.bitsPerPixel != right.bitsPerPixel)
        return left.bitsPerPixel < right.bitsPerPixel;
    if (left.size.x != right.size.x)
        return left.size.x < right.size.x;
    return left.size.y < right.size.y;
}

bool sf::operator>(const VideoMode& left, const VideoMode& right)
{
    return right < left;
}

bool sf::operator<=(const VideoMode& left, const VideoMode& right)
{
    return (right < left) == false;
}

bool sf::operator>=(const VideoMode& left, const VideoMode& right)
{
    return (left < right) == false;
}

// ---------------------------------------------------------------- Keyboard / Mouse

bool sf::Keyboard::isKeyPressed(const Key key)
{
    int count = 0;
    const Uint8* state = SDL_GetKeyboardState(&count);
    for (int i = 0; i < count; ++i)
    {
        if (state[i] != 0 && ToKey(SDL_GetKeyFromScancode(static_cast<SDL_Scancode>(i))) == key)
            return true;
    }
    return false;
}

bool sf::Keyboard::isKeyPressed(const Scancode code)
{
    int count = 0;
    const Uint8* state = SDL_GetKeyboardState(&count);
    for (int i = 0; i < count; ++i)
    {
        if (state[i] != 0 && ToScancode(static_cast<SDL_Scancode>(i)) == code)
            return true;
    }
    return false;
}

void sf::Keyboard::setVirtualKeyboardVisible(bool)
{
}

bool sf::Mouse::isButtonPressed(const Button button)
{
    const Uint32 state = SDL_GetMouseState(nullptr, nullptr);
    switch (button)
    {
    case Button::Left: return (state & SDL_BUTTON_LMASK) != 0;
    case Button::Right: return (state & SDL_BUTTON_RMASK) != 0;
    case Button::Middle: return (state & SDL_BUTTON_MMASK) != 0;
    case Button::Extra1: return (state & SDL_BUTTON_X1MASK) != 0;
    case Button::Extra2: return (state & SDL_BUTTON_X2MASK) != 0;
    }
    return false;
}

sf::Vector2i sf::Mouse::getPosition()
{
    int x = 0;
    int y = 0;
    SDL_GetMouseState(&x, &y);
    return { x, y };
}

sf::Vector2i sf::Mouse::getPosition(const WindowBase&)
{
    return getPosition();
}

void sf::Mouse::setPosition(Vector2i)
{
}

void sf::Mouse::setPosition(Vector2i, const WindowBase&)
{
}

// ---------------------------------------------------------------- WindowBase

sf::WindowBase::WindowBase() = default;

sf::WindowBase::WindowBase(const VideoMode mode, const String& title, const std::uint32_t style, const State state)
{
    WindowBase::create(mode, title, style, state);
}

sf::WindowBase::WindowBase(const VideoMode mode, const String& title, const State state)
{
    WindowBase::create(mode, title, state);
}

sf::WindowBase::WindowBase(WindowHandle)
{
}

sf::WindowBase::~WindowBase() = default;

sf::WindowBase::WindowBase(WindowBase&&) noexcept = default;

sf::WindowBase& sf::WindowBase::operator=(WindowBase&&) noexcept = default;

void sf::WindowBase::create(const VideoMode mode, const String&, std::uint32_t, State)
{
    if (OpenSdlWindow(mode, false) == false)
        return;

    m_size = mode.size;
    onCreate();
}

void sf::WindowBase::create(const VideoMode mode, const String& title, const State state)
{
    create(mode, title, Style::Default, state);
}

void sf::WindowBase::create(WindowHandle)
{
}

void sf::WindowBase::close()
{
    g_IsOpen = false;
}

bool sf::WindowBase::isOpen() const
{
    return g_IsOpen;
}

std::optional<sf::Event> sf::WindowBase::pollEvent()
{
    if (g_PendingEvents.empty())
    {
        SDL_Event sdlEvent;
        while (SDL_PollEvent(&sdlEvent) != 0)
            QueueSdlEvent(sdlEvent);
    }

    if (g_PendingEvents.empty())
        return std::nullopt;

    Event event = g_PendingEvents.front();
    g_PendingEvents.pop_front();

    if (const auto* resized = event.getIf<Event::Resized>())
    {
        m_size = resized->size;
        onResize();
    }

    return event;
}

std::optional<sf::Event> sf::WindowBase::waitEvent(Time)
{
    return pollEvent();
}

sf::Vector2i sf::WindowBase::getPosition() const
{
    return {};
}

void sf::WindowBase::setPosition(Vector2i)
{
}

sf::Vector2u sf::WindowBase::getSize() const
{
    return m_size;
}

void sf::WindowBase::setSize(const Vector2u size)
{
    if (g_SdlWindow == nullptr)
        return;

    SDL_SetWindowSize(g_SdlWindow, static_cast<int>(size.x), static_cast<int>(size.y));
    m_size = size;
    onResize();
}

void sf::WindowBase::setMinimumSize(const std::optional<Vector2u>&)
{
}

void sf::WindowBase::setMaximumSize(const std::optional<Vector2u>&)
{
}

void sf::WindowBase::setTitle(const String&)
{
}

void sf::WindowBase::setIcon(Vector2u, const std::uint8_t*)
{
}

void sf::WindowBase::setVisible(bool)
{
}

void sf::WindowBase::setMouseCursorVisible(const bool visible)
{
    SDL_ShowCursor(visible ? SDL_ENABLE : SDL_DISABLE);
}

void sf::WindowBase::setMouseCursorGrabbed(bool)
{
}

void sf::WindowBase::setKeyRepeatEnabled(const bool enabled)
{
    g_KeyRepeatEnabled = enabled;
}

void sf::WindowBase::setJoystickThreshold(float)
{
}

void sf::WindowBase::requestFocus()
{
}

bool sf::WindowBase::hasFocus() const
{
    return true;
}

sf::WindowHandle sf::WindowBase::getNativeHandle() const
{
    return {};
}

void sf::WindowBase::onCreate()
{
}

void sf::WindowBase::onResize()
{
}

// ---------------------------------------------------------------- Window

sf::Window::Window() = default;

sf::Window::Window(const VideoMode mode, const String& title, const std::uint32_t style, const State state, const ContextSettings& settings)
{
    Window::create(mode, title, style, state, settings);
}

sf::Window::Window(const VideoMode mode, const String& title, const State state, const ContextSettings& settings)
{
    Window::create(mode, title, state, settings);
}

sf::Window::Window(WindowHandle, const ContextSettings&)
{
}

sf::Window::~Window() = default;

sf::Window::Window(Window&&) noexcept = default;

sf::Window& sf::Window::operator=(Window&&) noexcept = default;

void sf::Window::create(const VideoMode mode, const String& title, const std::uint32_t style, const State state)
{
    create(mode, title, style, state, ContextSettings{});
}

void sf::Window::create(const VideoMode mode, const String&, std::uint32_t, State, const ContextSettings&)
{
    if (OpenSdlWindow(mode, true) == false)
        return;

    m_size = mode.size;
    onCreate();
}

void sf::Window::create(const VideoMode mode, const String& title, const State state)
{
    create(mode, title, Style::Default, state, ContextSettings{});
}

void sf::Window::create(const VideoMode mode, const String& title, const State state, const ContextSettings& settings)
{
    create(mode, title, Style::Default, state, settings);
}

void sf::Window::create(WindowHandle)
{
}

void sf::Window::create(WindowHandle, const ContextSettings&)
{
}

void sf::Window::close()
{
    WindowBase::close();
}

const sf::ContextSettings& sf::Window::getSettings() const
{
    static const ContextSettings settings{ .majorVersion = 3, .minorVersion = 0 };
    return settings;
}

void sf::Window::setVerticalSyncEnabled(bool)
{
    // requestAnimationFrame already paces the frames
}

void sf::Window::setFramerateLimit(const unsigned int limit)
{
    m_frameTimeLimit = limit > 0 ? seconds(1.0f / static_cast<float>(limit)) : Time::Zero;
}

bool sf::Window::setActive(bool) const
{
    return true;
}

void sf::Window::display()
{
    // the browser presents the canvas once the frame callback returns, only the pending batch has to go out
    web::FlushBatch();
}
