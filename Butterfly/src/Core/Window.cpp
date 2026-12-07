#include "Core/Common.hpp"
#include "Core/Window.hpp"
#include "Input/Input.hpp"
#include "Utils/Profiler.hpp"
#include <commdlg.h>

namespace Butterfly
{
	Window::Window(const std::string& name, uint32_t width, uint32_t height)
		: m_width(width), m_height(height), m_name(name)
	{
		BF_CORE_LOG_INFO("Initializing Window: %s", m_name.c_str());

		InitGLFW();
		BindGLFWCallbacks();
		BindOtherCallbacks();

		m_input = MakeScope<Input>(*this);
	}

	Window::~Window()
	{
		BF_CORE_LOG_INFO("Destroying Window: %s", m_name.c_str());
		m_input.reset();
	}

	bool Window::ShouldClose() const
	{
		return glfwWindowShouldClose(m_window);
	}

	void Window::Tick()
	{
		BF_PROFILE_EVENT()

		m_input->Poll();
		glfwPollEvents();
	}

	void Window::InitGLFW()
	{
		BF_CORE_LOG_INFO("	Initializing GLFW for Window: %s", m_name.c_str());

		if (!glfwInit())
		{
			BF_CORE_LOG_CRITICAL("Failed to initialize GLFW.");
		}

		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

		m_window = glfwCreateWindow(m_width, m_height, m_name.c_str(), nullptr, nullptr);
		if (!m_window)
		{
			glfwTerminate();
			BF_CORE_LOG_CRITICAL("Failed to initialize GLFW Window.");
		}

		glfwShowWindow(m_window);
		glfwMakeContextCurrent(m_window);
		m_hwnd = glfwGetWin32Window(m_window);
	}

	void Window::BindGLFWCallbacks()
	{
		BF_CORE_LOG_INFO("	Binding GLFW callbacks for Window: %s", m_name.c_str());

		glfwSetWindowUserPointer(m_window, &m_events);

		glfwSetWindowSizeCallback(m_window, [](GLFWwindow* window, int width, int height)
			{
				WindowResizeEvent event;
				event.Width = static_cast<uint32_t>(width);
				event.Height = static_cast<uint32_t>(height);

				if (event.Width == 0) event.Width = 1;
				if (event.Height == 0) event.Height = 1;

				WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
				data->OnWindowResize.Broadcast(event);
			});

		glfwSetKeyCallback(m_window, [](GLFWwindow* window, int key, int, int action, int)
			{
				if (action != 2)
				{
					KeyEvent event;
					event.Key = key;
					event.Pressed = action;

					WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
					data->OnKeyEvent.Broadcast(event);
				}
			});

		glfwSetCursorPosCallback(m_window, [](GLFWwindow* window, double deltaX, double deltaY)
			{
				MousePointerEvent event;
				event.X = static_cast<int>(deltaX);
				event.Y = static_cast<int>(deltaY);

				WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
				data->OnPointerEvent.Broadcast(event);
			});

		glfwSetMouseButtonCallback(m_window, [](GLFWwindow* window, int button, int action, int)
			{
				MouseButtonEvent event;
				event.Button = button;
				event.Pressed = action;

				WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
				data->OnMouseEvent.Broadcast(event);
			});

		glfwSetScrollCallback(m_window, [](GLFWwindow* window, double, double deltaY)
			{
				MouseScrollEvent event;
				event.Delta = static_cast<int>(deltaY);

				WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
				data->OnScrollEvent.Broadcast(event);
			});

		glfwSetWindowRefreshCallback(m_window, [](GLFWwindow* window)
			{
				WindowEvents* data = static_cast<WindowEvents*>(glfwGetWindowUserPointer(window));
				data->OnWindowRefresh.Broadcast();
			});
	}

	void Window::BindOtherCallbacks()
	{
		BF_CORE_LOG_INFO("	Binding other callbacks for Window: %s", m_name.c_str());

		m_windowResizeDispatcher.Subscribe(m_events.OnWindowResize, [&](const WindowResizeEvent &ev)
			{
				m_width = ev.Width;
				m_height = ev.Height;
			});
	}

	void Window::SetWindowTitle(const std::string& title)
	{
		m_name = title;
		glfwSetWindowTitle(m_window, title.c_str());
	}

	bool Window::OpenFileDialog(std::string& path) const
	{
		char fileName[MAX_PATH] = {};

		OPENFILENAMEA ofn{};
		ofn.lStructSize = sizeof(ofn);
		ofn.hwndOwner = glfwGetWin32Window(m_window);
		ofn.lpstrFile = fileName;
		ofn.nMaxFile = MAX_PATH;

		ofn.lpstrFilter =
			"All Files\0*.*\0";

		ofn.nFilterIndex = 1;
		ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

		if (GetOpenFileNameA(&ofn))
		{
			path = fileName;
			return true;
		}

		return false;
	}

	void Window::Resize(uint32_t width, uint32_t height)
	{
		BF_CORE_ASSERT(width > 0, "m_width cannot be 0");
		BF_CORE_ASSERT(height > 0, "m_height cannot be 0");
		glfwSetWindowSize(m_window, width, height);
	}

	void Window::SetFullscreen(bool fullscreen)
	{
		if (m_fullscreen == fullscreen)
		{
			BF_CORE_LOG_WARN("Window is already in the requested fullscreen state.");
			return;
		}

		m_fullscreen = fullscreen;
		if (fullscreen)
		{
			glfwGetWindowPos(m_window, &m_preFullScreenPos.x, &m_preFullScreenPos.y);
			m_preFullScreenSize.x = m_width;
			m_preFullScreenSize.y = m_height;
			GLFWmonitor* monitor = glfwGetPrimaryMonitor();
			const GLFWvidmode* mode = glfwGetVideoMode(monitor);
			glfwSetWindowMonitor(m_window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
		}
		else
		{
			glfwSetWindowMonitor(m_window, nullptr, m_preFullScreenPos.x, m_preFullScreenPos.y, m_preFullScreenSize.x, m_preFullScreenSize.y, 0);
		}
	}
}