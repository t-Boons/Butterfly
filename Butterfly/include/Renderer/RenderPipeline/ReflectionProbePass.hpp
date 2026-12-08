#pragma once

namespace Butterfly
{
    class GraphBuilder;
    struct SceneData;
    struct ViewData;

    class ReflectionProbePreperationPass
    {
    public:
        static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
    };

    class ReflectionProbePass
    {
    public:
        static void AddPass(GraphBuilder& builder, const SceneData& sceneData, const ViewData& viewData);
    };
}