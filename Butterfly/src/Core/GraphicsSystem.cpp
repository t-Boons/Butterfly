#include "Core/GraphicsSystem.hpp"
#include "Core/Window.hpp"
#include "Renderer/D3D12/D3D12Context.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/D3D12/D3D12Device.hpp"
#include "Renderer/SharedRenderResources.hpp"
#include "Core/Application.hpp"
#include "Renderer/D3D12/D3D12ShaderCompiler.hpp"

namespace Butterfly
{
    GraphicsSystem::GraphicsSystem(Window& window)
    {
        BF_CORE_LOG_INFO("Initializing Graphics System");

        bool useDebug = false;
        #ifdef BUTTERFLY_DEBUG
                useDebug = true;
        #endif

        m_shaderCompiler = MakeScope<D3D12ShaderCompiler>();

        m_device = MakeScope<D3D12Device>(useDebug);

        m_graphicsContext = MakeScope<GraphicsContext>(*m_device, window);
		m_renderer = MakeScope<Renderer>(*m_device, *this);

        m_sharedRenderResources = MakeScope<SharedRenderResources>(*m_device);

        BF_CORE_LOG_INFO("Graphics System initialized");
    }

    GraphicsSystem::~GraphicsSystem()
    {
        m_sharedRenderResources.reset();
        m_renderer.reset();
        m_graphicsContext.reset();
        m_device.reset();
        m_shaderCompiler.reset();
    }

    void GraphicsSystem::Render()
    {
		m_renderer->Render();
    }

    GraphicsSystem& GraphicsSystem::Get()
    {
        return Application::Get().GetGraphicsSystem();
    }
}