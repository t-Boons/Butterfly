add_subdirectory(lib/d3dx12)
add_subdirectory(lib/DirectXTex)
add_subdirectory(lib/dxc)
add_subdirectory(lib/entt)
add_subdirectory(lib/GLFW)
add_subdirectory(lib/glm)
add_subdirectory(lib/imgui)
add_subdirectory(lib/MikkTSpace)
add_subdirectory(lib/optick)
add_subdirectory(lib/stbimage)
add_subdirectory(lib/tinygltf)
add_subdirectory(lib/tinyobj)
add_subdirectory(lib/yaml-cpp)
add_subdirectory(lib/ImGuizmo)

add_library(Butterfly STATIC
    src/Core/Window.cpp
    src/Core/Application.cpp
    src/Core/Time.cpp
    src/Core/UUID.cpp
    src/Core/FileSystem.cpp
    src/Core/JobSystem.cpp

    src/Input/Input.cpp

    src/Level/Level.cpp
    src/Level/Entity.cpp
    src/Level/Registry/TransformComponent.cpp
    src/Level/Registry/SkyboxComponent.cpp
    src/Level/Registry/LightComponent.cpp

    src/Asset/Asset.cpp
    src/Asset/AssetRegistry.cpp
    src/Asset/AssetManager.cpp
    src/Asset/AssetTypes.cpp
    src/Asset/Importer/AssetImporter.cpp
    src/Asset/Importer/ImageImporter.cpp
    src/Asset/Importer/OBJImporter.cpp
    src/Asset/Importer/GLTFImporter.cpp
    src/Asset/Importer/MikkTSpaceWrapper.cpp
    
    src/Serialization/ENTT/ComponentRegistry.cpp

    src/Renderer/Renderer.cpp
    src/Renderer/ForwardRenderer.cpp
    src/Renderer/D3D12/D3D12Buffer.cpp
    src/Renderer/D3D12/D3D12Sampler.cpp
    src/Renderer/D3D12/D3D12Texture.cpp
    src/Renderer/D3D12/D3D12CommandList.cpp
    src/Renderer/D3D12/D3D12CommandQueue.cpp
    src/Renderer/D3D12/D3D12Context.cpp
    src/Renderer/D3D12/D3D12DescriptorAllocator.cpp
    src/Renderer/D3D12/D3D12Fence.cpp
    src/Renderer/D3D12/D3D12ShaderCompiler.cpp
    src/Renderer/D3D12/D3D12GraphicsCommands.cpp
    src/Renderer/D3D12/D3D12Pipeline.cpp
    src/Renderer/D3D12/D3D12Resource.cpp
    src/Renderer/D3D12/D3D12Shader.cpp
    src/Renderer/D3D12/D3D12ShaderVariables.cpp
    src/Renderer/D3D12/D3D12View.cpp
    src/Renderer/D3D12/D3D12Device.cpp
    src/Renderer/D3D12/D3D12StagingBuffer.cpp
    src/Renderer/SharedRenderResources.cpp
    src/Renderer/Camera.cpp
    src/Renderer/Material.cpp
    src/Renderer/ShadowMap.cpp
    src/Renderer/View.cpp
    src/Renderer/Scene.cpp
    src/Renderer/DebugRenderer.cpp

    src/Renderer/RenderPipeline/ForwardRenderPass.cpp
    src/Renderer/RenderPipeline/SkyboxPass.cpp
    src/Renderer/RenderPipeline/ColorSpaceCorrectionPass.cpp
    src/Renderer/RenderPipeline/ShadowRenderPipelineStage.cpp
    src/Renderer/RenderPipeline/DebugLinesPass.cpp
    src/Renderer/RenderPipeline/ReflectionProbePass.cpp

    src/Renderer/Graph/Graph.cpp
    src/Renderer/Graph/GraphBuilder.cpp
    src/Renderer/Graph/GraphTransientResourceCache.cpp
)

# Consumers reusing the PCH must use the same Windows header definitions.
target_compile_definitions(Butterfly PUBLIC NOMINMAX WIN32_LEAN_AND_MEAN)
target_precompile_headers(Butterfly PRIVATE include/Core/Common.hpp)

target_include_directories(Butterfly
    PUBLIC
        include)

target_link_libraries(Butterfly
    PUBLIC
        d3dx12
        dxc
        entt
        glfw
        glm
        imgui
        mikktspace
        optick
        tinygltf
        tinyobj
        yaml-cpp
        imguizmo
        DirectXTex
        d3d12
        dxgi)
