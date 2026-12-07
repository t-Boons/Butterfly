#include "Renderer/View.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

namespace Butterfly
{
    ViewData::ViewData()
    {
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).CameraDataBuffer = MakeScope<TypedConstantBuffer<GPUStructs::CameraData>>();
            Frames.Get(i).FrameDataBuffer = MakeScope<TypedConstantBuffer<GPUStructs::FrameData>>();
            Frames.Get(i).GraphResources = MakeScope<GraphTransientResourceCache>();
        }
    }

    ViewData::~ViewData() = default;
}