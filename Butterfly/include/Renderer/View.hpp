#pragma once
#include "Renderer/RenderIncludes.hpp"
#include "Renderer/GPUStructs.hpp"

#include "ShadowMap.hpp"

#include "Renderer/RenderPipeline/SkyboxRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ColorspaceCorrectionRenderPipelinestage.hpp"
#include "Renderer/RenderPipeline/PBRRenderPipelineStage.hpp"
#include "Renderer/RenderPipeline/ShadowRenderPipelineStage.hpp"

namespace Butterfly
{
    struct RenderSettings
    {
        bool ShouldBeRendered = true;
        ColorSpace ColorSpace = ColorSpace::SRGB;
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

    class RenderPipeline;
    struct ViewData
    {
        ViewData();

        struct Frame
        {
            RefPtr<TypedConstantBuffer<GPUStructs::FrameData>> FrameDataBuffer;
            RefPtr<TypedConstantBuffer<GPUStructs::CameraData>> CameraDataBuffer;
            RefPtr<GraphTransientResourceCache> GraphResources;
        };

        const RefPtr<TypedConstantBuffer<GPUStructs::FrameData>> &GetFrameDataBuffer() const { return Frames.Get(FrameIndex).FrameDataBuffer; }
        const RefPtr<TypedConstantBuffer<GPUStructs::CameraData>> &GetCameraDataBuffer() const { return Frames.Get(FrameIndex).CameraDataBuffer; }

        PerFrame<Frame> Frames;
        CameraData CurrentCameraData;
        ShadowMapBuffer ShadowMaps;
        std::vector<RenderObject> CulledRenderObjects;
        uint32_t MeshesInLevel = 0;
        glm::ivec2 Size;

        std::array<std::array<Frustum, CUBEMAP_SLICES>, MAX_LIGHTS> ShadowLightFrustums;
        std::array<std::array<std::vector<RenderObject>, CUBEMAP_SLICES>, MAX_LIGHTS> ShadowRenderObjects;

        RefPtr<Texture> ColorTarget;
        RefPtr<Texture> DepthTarget;

        uint32_t FrameIndex = 0;
        uint32_t FenceValue = 0;
    };

    class IScene;
    class IViewportClient
    {
    public:
        virtual ~IViewportClient() = default;

        virtual const IScene* GetScene() const = 0;
        virtual CameraData GetCamera() const = 0;
        virtual RenderSettings GetSettings() const = 0;
        virtual glm::ivec2 GetViewportSize() const = 0;
        virtual void OnResize(const glm::ivec2 &size) = 0;
        virtual std::string GetName() const = 0;
        virtual void OnPreRender() = 0;
        virtual void OnPostRender() = 0;
        virtual void OnRender() = 0;
    };
}