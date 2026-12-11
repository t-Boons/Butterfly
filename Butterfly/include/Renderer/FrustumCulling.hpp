#pragma once
#include "Core/Common.hpp"
#include "Math/AABB.hpp"
#include "Renderer/GPUStructs.hpp"
#include "Renderer/SceneProxy.hpp"

namespace Butterfly
{
    struct ModelProxy;
    struct RenderProxy;
    template <typename T>
    class TypedStructuredBuffer;

    struct CulledRenderProxies
    {
        std::vector<RenderProxy> Data;
    };

    class FrustumCuller
    {
    public:
        FrustumCuller();
        ~FrustumCuller();

        void SetCullingFrustum(const glm::mat4& viewProjection);
        void FetchCulledRenderProxies(CulledRenderProxies& objects);

        void AddModelProxy(const ModelProxy& meshProxy);

        void Start(uint32_t frameIndex);
        void Write();


        int GetMeshDataBufferView(uint32_t frameIndex) const;
        int GetModelDataBufferView(uint32_t frameIndex) const;
        uint32_t GetMeshDataBufferNum(uint32_t frameIndex) const;
        uint32_t GetModelDataBufferNum(uint32_t frameIndex) const;

    private:
        Frustum m_frustum;
        std::vector<std::pair<RenderProxy, AABB>> m_renderProxiesAndBounds;
        uint32_t m_activeFrameIndex = 0;

        PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::Mesh>>> m_meshDataBuffers;
        PerFrame<ScopePtr<TypedStructuredBuffer<GPUStructs::Model>>> m_modelDataBuffers;
    };
}