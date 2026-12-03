#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    class Window;
    class GraphicsContext;
    class Renderer;
    class D3D12Device;
    class D3D12ShaderCompiler;
    class SharedRenderResources;
    class GraphicsSystem
    {
    public:
        GraphicsSystem(Window& window);
        ~GraphicsSystem();

        GraphicsContext& GetGraphicsContext() const { return *m_graphicsContext; }
        Renderer& GetRenderer() const { return *m_renderer; }
        D3D12Device& GetDevice() const { return *m_device; }
        SharedRenderResources& GetSharedRenderResources() const { return *m_sharedRenderResources; }
        D3D12ShaderCompiler& GetShaderCompiler() const { return *m_shaderCompiler; }

        void Render();

        static GraphicsSystem& Get();
    private:

        ScopePtr<GraphicsContext> m_graphicsContext;
        ScopePtr<Renderer> m_renderer;
        ScopePtr<D3D12Device> m_device;
        ScopePtr<SharedRenderResources> m_sharedRenderResources;
        ScopePtr<D3D12ShaderCompiler> m_shaderCompiler;
    };
}