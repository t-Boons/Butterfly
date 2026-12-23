#include "Renderer/FrustumCulling.hpp"
#include "Renderer/SceneProxy.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

namespace Butterfly
{
    FrustumCuller::FrustumCuller()
    {
        TypedStructuredBufferDesc desc;
        desc.NumElements = 1024;
        desc.HeapType = HeapType::Upload;

        for(uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            m_meshDataBuffers.Get(i) = MakeScope<TypedStructuredBuffer<GPUStructs::Mesh>>(desc);
            m_modelDataBuffers.Get(i) = MakeScope<TypedStructuredBuffer<GPUStructs::Model>>(desc);
        }
    }

    FrustumCuller::~FrustumCuller()
    {
        for(uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            m_meshDataBuffers.Get(i).reset();
            m_modelDataBuffers.Get(i).reset();
        }
    }

    void FrustumCuller::SetCullingFrustum(const glm::mat4& viewProjection)
    {
        m_frustum = Frustum{viewProjection, {}};
        m_frustum.UpdatePlanes();
    }

    void FrustumCuller::FetchCulledRenderProxies(CulledRenderProxies& objects)
    {
        objects.Data.clear();

        for (const auto& [renderProxy, objectBounds] : m_renderProxiesAndBounds)
        {
            if (objectBounds.IntersectsFrustum(m_frustum))
            {
                objects.Data.push_back(renderProxy);
            }
        }
    }

    void FrustumCuller::AddModelProxy(const ModelProxy &meshProxy)
    {
        const uint32_t modelBufferIndex = m_modelDataBuffers.Get(m_activeFrameIndex)->Size();

        for (const auto &subm : meshProxy.Mesh->GetSubMeshes())
        {
            RenderProxy renderProxy;
            renderProxy.Entity = meshProxy.Entity;
            renderProxy.MeshAsset = meshProxy.Mesh;
            renderProxy.SubMesh = subm;
            renderProxy.ModelDataArrayIndex = modelBufferIndex;
            renderProxy.WorldBounds = meshProxy.WorldBounds;

            const AABB objectBounds = subm.SubBounds.Transform(meshProxy.ModelMatrix);
            
            m_renderProxiesAndBounds.push_back({std::move(renderProxy), std::move(objectBounds)});
        }

        GPUStructs::Mesh meshData;
        meshData.PositionBuffer = meshProxy.Mesh->GPUPositions->GetSRV().GetViewIndex();
        meshData.NormalBuffer = meshProxy.Mesh->GPUNormals ? meshProxy.Mesh->GPUNormals->GetSRV().GetViewIndex() : -1;
        meshData.TangentBuffer = meshProxy.Mesh->GPUTangents ? meshProxy.Mesh->GPUTangents->GetSRV().GetViewIndex() : -1;
        meshData.UVBuffer = meshProxy.Mesh->GPUUVs ? meshProxy.Mesh->GPUUVs->GetSRV().GetViewIndex() : -1;
        m_meshDataBuffers.Get(m_activeFrameIndex)->Data.push_back(meshData);

        GPUStructs::Model model;
        model.ModelMatrix = meshProxy.ModelMatrix;
        model.InverseModelMatrix = glm::inverse(model.ModelMatrix);
        model.NormalMatrix = glm::transpose(glm::inverse(model.ModelMatrix));
        
        if (meshProxy.Mesh->GetSDF())
        {
            model.SDFResolution = glm::vec4(meshProxy.Mesh->GetSDF()->GetSDFResolution(), 0.0f);
            model.SDFTextureIndex = meshProxy.Mesh->GetSDF()->GetSDFTexture()->GetSRV(SRVTextureViewInfo::Texture2D()).GetViewIndex();
            model.SDFBoundsMin = glm::vec4(meshProxy.Mesh->GetSDF()->GetSDFBounds().Min, 0.0f);
            model.SDFBoundsSize = glm::vec4(meshProxy.Mesh->GetSDF()->GetSDFBounds().GetSize(), 0.0f);
        }
        else
        {
            model.SDFTextureIndex = -1;
        }

        m_modelDataBuffers.Get(m_activeFrameIndex)->Data.push_back(model);
    }

        void FrustumCuller::Start(uint32_t frameIndex)
        {
            m_activeFrameIndex = frameIndex;
            m_meshDataBuffers.Get(m_activeFrameIndex)->Clear();
            m_modelDataBuffers.Get(m_activeFrameIndex)->Clear();
            m_renderProxiesAndBounds.clear();
        }

        void FrustumCuller::Write()
        {
            m_modelDataBuffers.Get(m_activeFrameIndex)->Write();
            m_meshDataBuffers.Get(m_activeFrameIndex)->Write();
        }

        int FrustumCuller::GetMeshDataBufferView(uint32_t frameIndex) const
        {
            return m_meshDataBuffers.Get(frameIndex)->GetSRV().GetViewIndex();
        }

        int FrustumCuller::GetModelDataBufferView(uint32_t frameIndex) const
        {
            return m_modelDataBuffers.Get(frameIndex)->GetSRV().GetViewIndex();
        }

        uint32_t FrustumCuller::GetMeshDataBufferNum(uint32_t frameIndex) const
        {
            return m_meshDataBuffers.Get(frameIndex)->Data.size();
        }

        uint32_t FrustumCuller::GetModelDataBufferNum(uint32_t frameIndex) const
        {
            return m_modelDataBuffers.Get(frameIndex)->Data.size();
        }
    }