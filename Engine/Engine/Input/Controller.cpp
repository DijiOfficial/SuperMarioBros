#include "Controller.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <XInput.h>
#include <chrono>
#include <iostream>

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
