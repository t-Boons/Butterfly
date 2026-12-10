#include "Renderer/View.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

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
}
