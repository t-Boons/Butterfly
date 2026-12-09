#pragma once
#include <glfw/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <glfw/glfw3native.h>

#include "Core/Common.hpp"
#include "Renderer/D3D12/D3D12Context.hpp"
#include "EventDispatcher.hpp"
#include "Core/WindowEvents.hpp"

namespace Butterfly
{
	class Input;

	class Window : private NonCopyable
	{
	public:
		Window(const std::string& name, uint32_t width, uint32_t height);
		~Window();

		bool ShouldClose() const;
		void Tick();

		uint32_t GetWidth() const { return m_width; }
		uint32_t GetHeight() const { return m_height; }
		std::string GetName() const { return m_name; }
		GLFWwindow* GetGLFWWindow() const { return m_window; }
		HWND GetHWND() const { return m_hwnd; }
		float GetAspectRatio() const { return static_cast<float>(m_width) / static_cast<float>(m_height); }
		bool OpenFileDialog(std::string& path) const;
		void SetWindowTitle(const std::string& title);
		WindowEvents& GetEvents() { return m_events; }
		Input& GetInput() { return *m_input; }

		void Resize(uint32_t width, uint32_t height);

		void SetFullscreen(bool fullscreen);
		bool GetFullscreen() const { return m_fullscreen; }

	private:
		void InitGLFW();
		void BindGLFWCallbacks();
		void BindOtherCallbacks();

		uint32_t m_width;
		uint32_t m_height;
		GLFWwindow* m_window;
		std::string m_name;
		HWND m_hwnd;
		WindowEvents m_events;

		bool m_fullscreen = false;
		glm::ivec2 m_preFullScreenPos;
		glm::ivec2 m_preFullScreenSize;

		EventReceiver<WindowResizeEvent> m_windowResizeDispatcher;

		ScopePtr<Input> m_input;
	};
}
