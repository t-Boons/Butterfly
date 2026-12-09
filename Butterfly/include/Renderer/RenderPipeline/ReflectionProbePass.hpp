#pragma once

namespace Butterfly
{
    class GraphBuilder;
    class UniformBufferView;
    struct SceneData;

    class ReflectionProbePass
    {
    public:
        static void AddPass(GraphBuilder& builder, SceneData& sceneData, const UniformBufferView& frameData);
    };
}
