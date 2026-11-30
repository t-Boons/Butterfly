#include "Renderer/View.hpp"
#include "Renderer/RenderPipeline/RenderPipeline.hpp"
#include "Renderer/Renderer.hpp"

namespace Butterfly
{
    ViewData::ViewData()
    {
        for (uint32_t i = 0; i < NUM_RENDER_BUFFERS; ++i)
        {
            Frames.Get(i).CameraDataBuffer = MakeRef<TypedConstantBuffer<GPUStructs::CameraData>>();
            Frames.Get(i).FrameDataBuffer = MakeRef<TypedConstantBuffer<GPUStructs::FrameData>>();
            Frames.Get(i).GraphResources = MakeRef<GraphTransientResourceCache>();
        }

        Pipeline = MakeRef<RenderPipeline>();
        
    }
}