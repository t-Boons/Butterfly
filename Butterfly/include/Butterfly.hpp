#pragma once

// Platform agnostic types.
#include "Renderer/CommandList.hpp"

// Core types.
#include "Core/Common.hpp"
#include "Core/Window.hpp"
#include "Core/WindowEvents.hpp"
#include "Core/Application.hpp"
#include "Core/Time.hpp"
#include "Core/FileSystem.hpp"
#include "Core/JobSystem.hpp"
#include "Input/Input.hpp"

// Asset types
#include "Asset/AssetManager.hpp"
#include "Asset/AssetRegistry.hpp"
#include "Asset/AssetTypes.hpp"

// Level and Registry
#include "Level/Level.hpp"
#include "Level/Registry/TransformComponent.hpp"
#include "Level/Registry/MeshRendererComponent.hpp"
#include "Level/Registry/NameComponent.hpp"
#include "Level/Registry/SkyboxComponent.hpp"
#include "Level/Registry/CameraComponent.hpp"

#include "Renderer/Renderer.hpp"
#include "Renderer/ForwardRenderer.hpp"
#include "Renderer/ImGUIRenderer.hpp"
#include "Renderer/Camera.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"

#include "Renderer/RenderPipeline/SkyboxPass.hpp"
#include "Renderer/RenderPipeline/ForwardRenderPass.hpp"
#include "Renderer/RenderPipeline/ColorSpaceCorrectionPass.hpp"
#include "Renderer/RenderPipeline/ShadowRenderPipelineStage.hpp"

#include "Serialization/ENTT/ComponentRegistry.hpp"

#include "Renderer/Scene.hpp"
#include "Renderer/View.hpp"

// Butterfly types.
#include "Renderer/D3D12/D3D12Sampler.hpp"
#include "Renderer/D3D12/D3D12Buffer.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"

// Butterfly (Render)Graph
#include "Renderer/Graph/GraphBuilder.hpp"
#include "Renderer/Graph/Graph.hpp"
#include "Renderer/Graph/Blackboard.hpp"
#include "Renderer/Graph/GraphTransientResourceCache.hpp"

// Utils.
#include "Utils/Utils.hpp"
#include "Utils/Profiler.hpp"
