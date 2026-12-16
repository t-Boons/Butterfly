#include "Renderer/View.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/RenderPipeline.hpp"
#include "Renderer/Scene.hpp"

namespace Butterfly
{
    ViewData::ViewData()
    {
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).ViewDataBuffer = MakeScope<TypedConstantBuffer<GPUStructs::ViewData>>();
        }
    }

    ViewData::~ViewData() = default;

    static void ClearViewportTargets(GraphBuilder& builder, Texture& renderTarget, Texture& depthTarget, const glm::vec4& clearColor)
    {
        builder.AddPass("ClearRenderTargetPass", [clearColor, &renderTarget, &depthTarget](D3D12CommandList& commandList)
        {
            commandList.StartRasterPass("Clear Render Target: " + renderTarget.GetDebugName());
            commandList.ClearRenderTargets({ .ColorTarget = &renderTarget, .DepthStencilTarget = &depthTarget, .ClearColor = clearColor });
            commandList.EndRasterPass();
        });
    }

    void RenderViewport(GraphBuilder& builder, const IViewportClient& viewClient, const SceneData& sceneData, ViewData& viewData)
    {
        const RenderSettings renderSettings = viewClient.GetSettings();

        if(!renderSettings.ShouldBeRendered)
        {
            ClearViewportTargets(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);
            return;
        }

        ClearViewportTargets(builder, *viewData.ColorTarget, *viewData.DepthTarget, sceneData.SkyEnviroment.SkyColor);

        ShadowMapPass::AddPass(builder, sceneData, viewData.Shadows.GetDraws(), viewData.Shadows.GetBuffer(viewData.FrameIndex).GetSRV(), "Directional Shadows");
        SkyboxPass::AddPass(builder, sceneData, viewData);
        ForwardRenderPass::AddPass(builder, sceneData, viewData);

        if (renderSettings.DrawDebugLines) DebugLinesPass::AddPass(builder, sceneData, viewData);
    }
    
    void ValidateViewport(IViewportClient* client, ViewData& data)
    {
        glm::ivec2 viewportSize = client->GetViewportSize();
        viewportSize = glm::max(viewportSize, glm::ivec2(1, 1));

        if(!data.ColorTarget || data.ColorTarget->GetWidth() != viewportSize.x || data.ColorTarget->GetHeight() != viewportSize.y)
        {
            data.ColorTarget.reset();
            data.DepthTarget.reset();

            TextureDesc desc;
            desc.Width = viewportSize.x;
            desc.Height = viewportSize.y;
            desc.Format = DXGI_FORMAT_R11G11B10_FLOAT;
            desc.ViewTypes = TextureDesc::RenderTargetable | TextureDesc::ShaderResource | TextureDesc::UnorderedAccess;
            data.ColorTarget = D3D12Device::CreateTexture(desc);

            desc.Format = DXGI_FORMAT_D32_FLOAT;
            desc.ViewTypes = TextureDesc::DepthStencilable | TextureDesc::ShaderResource;
            data.DepthTarget = D3D12Device::CreateTexture(desc);

            client->OnResize(viewportSize);
        }
    }

    void UpdateViewport(IViewportClient* client, ViewData& data, SceneData& sceneData, uint32_t frameIndex, uint64_t fenceValue)
    {
        BF_PROFILE_EVENT();

        ValidateViewport(client, data);

        data.FrameIndex = frameIndex;
        data.FenceValue = fenceValue;
        data.Size = glm::max(client->GetViewportSize(), glm::ivec2(1, 1));

        CameraData cameraData = client->GetCamera();

        auto& viewDataBuffer = data.Frames.Get(frameIndex).ViewDataBuffer->Data;
        viewDataBuffer.Camera.ViewProjection = cameraData.ViewProjection;
        viewDataBuffer.Camera.InverseProjection = cameraData.InverseProjection;
        viewDataBuffer.Camera.InverseView = cameraData.InverseView;
        viewDataBuffer.Camera.CameraPosition = cameraData.CameraPosition;
        viewDataBuffer.Camera.Near = cameraData.Near;
        viewDataBuffer.Camera.Far = cameraData.Far;

        data.Shadows.Collect(sceneData, cameraData);
        const auto& shadowBuffer = data.Shadows.GetBuffer(frameIndex);


        sceneData.RenderObjectCuller.SetCullingFrustum(cameraData.ViewProjection);
        sceneData.RenderObjectCuller.FetchCulledRenderProxies(data.CulledRenderProxies);

        viewDataBuffer.NumShadowMaps = static_cast<int>(shadowBuffer.GetNumWritten());
        viewDataBuffer.ShadowMapBuffer = shadowBuffer.GetSRV().GetViewIndex();
        data.Frames.Get(frameIndex).ViewDataBuffer->Write();
    }
}
