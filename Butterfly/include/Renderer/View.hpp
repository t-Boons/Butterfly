#pragma once
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/SceneProxy.hpp"
#include "Renderer/ShadowMap.hpp"

namespace Butterfly
{
    struct RenderSettings
    {
        bool ShouldBeRendered = true;
        bool DrawDebugLines = false;
    };

    struct CameraData
    {
        glm::mat4 ViewProjection;
        glm::mat4 InverseProjection;
        glm::mat4 InverseView;
        glm::vec3 CameraPosition;
        float Near;
        float Far;
    };

    class D3D12Device;
    struct ViewData
    {
        ViewData();
        ~ViewData();

        struct Frame
        {
            ScopePtr<TypedConstantBuffer<GPUStructs::ViewData>> ViewDataBuffer;
            ScopePtr<TypedStructuredBuffer<GPUStructs::ReflectionProbeModelIndices>> ReflectionProbeModelIndicesBuffer;
        };

        const TypedConstantBuffer<GPUStructs::ViewData>& GetViewDataBuffer() const { return *Frames.Get(FrameIndex).ViewDataBuffer; }

        PerFrame<Frame> Frames;
        CameraData CurrentCameraData;
        ViewDataShadows Shadows;
        CulledRenderProxies CulledRenderProxies;
        uint32_t MeshesInLevel = 0;
        glm::ivec2 Size;

        ScopePtr<Texture> ColorTarget;
        ScopePtr<Texture> DepthTarget;

        uint32_t FrameIndex = 0;
        uint64_t FenceValue = 0;
    };

    class GraphBuilder;
    class IScene;
    struct SceneData;
    class IViewportClient
    {
    public:
        virtual ~IViewportClient() = default;

        virtual const IScene* GetScene() const = 0;
        virtual CameraData GetCamera() const = 0;
        virtual RenderSettings GetSettings() const = 0;
        virtual glm::ivec2 GetViewportSize() const = 0;
        virtual std::string GetName() const = 0;

        virtual void OnResize(const glm::ivec2 &size) {}
    };

    void RenderViewport(GraphBuilder& builder, const IViewportClient& viewClient, const SceneData& sceneData, ViewData& viewData);
    void UpdateViewport(IViewportClient* client, ViewData& data, SceneData& sceneData, uint32_t frameIndex, uint64_t fenceValue);
}
