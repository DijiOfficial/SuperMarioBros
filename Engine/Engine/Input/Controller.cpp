#include "Controller.h"

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#include <array>
#include <utility>
#else
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <XInput.h>
#include <chrono>
#include <iostream>
#endif

#ifdef __EMSCRIPTEN__
class diji::Controller::XInput final
{
public:
	explicit XInput(const int controllerIdx)
		: m_ControllerIdx{ controllerIdx }
	{
		if (SDL_WasInit(SDL_INIT_GAMECONTROLLER) == 0)
			SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
	}
	~XInput()
	{
		if (m_GameControllerPtr != nullptr)
			SDL_GameControllerClose(m_GameControllerPtr);
	}

	XInput(const XInput& other) = delete;
	XInput(XInput&& other) = delete;
	XInput& operator=(const XInput& other) = delete;
	XInput& operator=(XInput&& other) = delete;

	void ProcessControllerInput()
	{
		if (m_GameControllerPtr != nullptr && SDL_GameControllerGetAttached(m_GameControllerPtr) == SDL_FALSE)
		{
			SDL_GameControllerClose(m_GameControllerPtr);
			m_GameControllerPtr = nullptr;
		}

		if (m_GameControllerPtr == nullptr && m_ControllerIdx < SDL_NumJoysticks() && SDL_IsGameController(m_ControllerIdx))
			m_GameControllerPtr = SDL_GameControllerOpen(m_ControllerIdx);

		m_PreviousButtons = m_CurrentButtons;
		m_CurrentButtons = 0;

		if (m_GameControllerPtr != nullptr)
		{
			SDL_GameControllerUpdate();
			for (const auto& [sdlButton, button] : BUTTON_MAP)
			{
				if (SDL_GameControllerGetButton(m_GameControllerPtr, sdlButton))
					m_CurrentButtons |= static_cast<unsigned int>(button);
			}

			if (SDL_GameControllerGetAxis(m_GameControllerPtr, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > TRIGGER_THRESHOLD)
				m_CurrentButtons |= static_cast<unsigned int>(Button::LeftTrigger);

			if (SDL_GameControllerGetAxis(m_GameControllerPtr, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > TRIGGER_THRESHOLD)
				m_CurrentButtons |= static_cast<unsigned int>(Button::RightTrigger);
		}

		const auto buttonChanges = m_CurrentButtons ^ m_PreviousButtons;
		m_ButtonsPressedThisFrame = buttonChanges & m_CurrentButtons;
		m_ButtonsReleasedThisFrame = buttonChanges & (~m_CurrentButtons);
	}

	bool IsDownThisFrame(const unsigned int button) const { return m_ButtonsPressedThisFrame & button; }
	bool IsUpThisFrame(const unsigned int button) const { return m_ButtonsReleasedThisFrame & button; }
	bool IsPressed(const unsigned int button) const { return m_CurrentButtons & button; }

private:
	static constexpr Sint16 TRIGGER_THRESHOLD{ 30 * 128 };
	static constexpr std::array<std::pair<SDL_GameControllerButton, Button>, 14> BUTTON_MAP
	{{
		{ SDL_CONTROLLER_BUTTON_DPAD_UP, Button::DPadUp },
		{ SDL_CONTROLLER_BUTTON_DPAD_DOWN, Button::DPadDown },
		{ SDL_CONTROLLER_BUTTON_DPAD_LEFT, Button::DPadLeft },
		{ SDL_CONTROLLER_BUTTON_DPAD_RIGHT, Button::DPadRight },
		{ SDL_CONTROLLER_BUTTON_START, Button::Start },
		{ SDL_CONTROLLER_BUTTON_BACK, Button::Back },
		{ SDL_CONTROLLER_BUTTON_LEFTSTICK, Button::LeftThumb },
		{ SDL_CONTROLLER_BUTTON_RIGHTSTICK, Button::RightThumb },
		{ SDL_CONTROLLER_BUTTON_LEFTSHOULDER, Button::LeftShoulder },
		{ SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, Button::RightShoulder },
		{ SDL_CONTROLLER_BUTTON_A, Button::A },
		{ SDL_CONTROLLER_BUTTON_B, Button::B },
		{ SDL_CONTROLLER_BUTTON_X, Button::X },
		{ SDL_CONTROLLER_BUTTON_Y, Button::Y }
	}};

	int m_ControllerIdx{};
	SDL_GameController* m_GameControllerPtr = nullptr;
	unsigned int m_PreviousButtons{};
	unsigned int m_CurrentButtons{};
	unsigned int m_ButtonsPressedThisFrame{};
	unsigned int m_ButtonsReleasedThisFrame{};
};
#else
class diji::Controller::XInput final
{
public:
	explicit XInput(const int controllerIdx) 
		: m_ControllerIdx{ controllerIdx }
	{
		//this does not work the way I intended
		XINPUT_STATE state;
		ZeroMemory(&state, sizeof(XINPUT_STATE));
		const DWORD dwResult = XInputGetState(controllerIdx, &state);
		m_IsConnected = dwResult == ERROR_SUCCESS;
		m_NextConnectionCheckTime = std::chrono::steady_clock::now() + CONNECTION_CHECK_INTERVAL_SECONDS;

		if (dwResult != ERROR_SUCCESS)
		{
			switch (dwResult)
			{
			case ERROR_DEVICE_NOT_CONNECTED:
				std::cout << "Controller error! Device not connected! \n";
				break;
			case ERROR_NOT_SUPPORTED:
				std::cout << "Controller error! Not supported! \n";
				break;
			default:
				std::cout << "Controller error! \n";
				break;
			}
		}
	}
	~XInput() = default;

	XInput(const XInput& other) = delete;
	XInput(XInput&& other) = delete;
	XInput& operator=(const XInput& other) = delete;
	XInput& operator=(XInput&& other) = delete;

	void ProcessControllerInput()
	{
		CopyMemory(&m_PreviousState, &m_CurrentState, sizeof(XINPUT_STATE));
		ZeroMemory(&m_CurrentState, sizeof(XINPUT_STATE));
		if (m_IsConnected || std::chrono::steady_clock::now() >= m_NextConnectionCheckTime)
		{
			m_IsConnected = XInputGetState(m_ControllerIdx, &m_CurrentState) == ERROR_SUCCESS;
			if (m_IsConnected == false)
			{
				ZeroMemory(&m_CurrentState, sizeof(XINPUT_STATE));
				m_NextConnectionCheckTime = std::chrono::steady_clock::now() + CONNECTION_CHECK_INTERVAL_SECONDS;
			}
		}

		m_PreviousButtons = m_CurrentButtons;
		m_CurrentButtons = m_CurrentState.Gamepad.wButtons;

		if (m_CurrentState.Gamepad.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
			m_CurrentButtons |= static_cast<unsigned int>(Button::LeftTrigger);

		if (m_CurrentState.Gamepad.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD)
			m_CurrentButtons |= static_cast<unsigned int>(Button::RightTrigger);

		const auto buttonChanges = m_CurrentButtons ^ m_PreviousButtons;
		m_ButtonsPressedThisFrame = buttonChanges & m_CurrentButtons;
		m_ButtonsReleasedThisFrame = buttonChanges & (~m_CurrentButtons);
	}

	bool IsDownThisFrame(const unsigned int button) const { return m_ButtonsPressedThisFrame & button; }
	bool IsUpThisFrame(const unsigned int button) const { return m_ButtonsReleasedThisFrame & button; }
	bool IsPressed(const unsigned int button) const { return m_CurrentButtons & button; }

private:
	static constexpr std::chrono::seconds CONNECTION_CHECK_INTERVAL_SECONDS{ 1 };

	int m_ControllerIdx{};
	bool m_IsConnected{};
	std::chrono::steady_clock::time_point m_NextConnectionCheckTime{};
	XINPUT_STATE m_PreviousState{};
	XINPUT_STATE m_CurrentState{};
	unsigned int m_PreviousButtons{};
	unsigned int m_CurrentButtons{};
	unsigned int m_ButtonsPressedThisFrame{};
	unsigned int m_ButtonsReleasedThisFrame{};
};
#endif

diji::Controller::Controller(int controllerIdx) 
	: m_XInputUPtr{ std::make_unique<XInput>(controllerIdx) }
{
}

diji::Controller::~Controller() noexcept = default; // has to be defined in cpp otherwise std:unique_ptr will complain

void diji::Controller::ProcessControllerInput() const
{
	m_XInputUPtr->ProcessControllerInput();
}

bool diji::Controller::IsKeyDownThisFrame(const Button& button) const
{
	return m_XInputUPtr->IsDownThisFrame(static_cast<unsigned int>(button));
}

bool diji::Controller::IsKeyUpThisFrame(const Button& button) const
{
	return m_XInputUPtr->IsUpThisFrame(static_cast<unsigned int>(button));
}

bool diji::Controller::IsPressed(const Button& button) const
{
	return m_XInputUPtr->IsPressed(static_cast<unsigned int>(button));
}
