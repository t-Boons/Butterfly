#include "Renderer/View.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

namespace Butterfly
{
    ViewData::ViewData(D3D12Device& device)
    {
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).CameraDataBuffer = MakeRef<TypedConstantBuffer<GPUStructs::CameraData>>(device);
            Frames.Get(i).FrameDataBuffer = MakeRef<TypedConstantBuffer<GPUStructs::FrameData>>(device);
            Frames.Get(i).GraphResources = MakeRef<GraphTransientResourceCache>(device);
        }
    }
}