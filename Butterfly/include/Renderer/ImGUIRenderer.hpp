#pragma once
#include "Core/Common.hpp"
#include "Core/FileSystem.hpp"
#include "imgui/imgui_impl_dx12.h"
#include "imgui/imgui_impl_glfw.h"

namespace Butterfly
{

    class ImGUIRenderer
    {
    public:
        ImGUIRenderer()
        {
            ImGui::CreateContext();

            ImGuizmo::SetImGuiContext(ImGui::GetCurrentContext());

            ImGuiIO& io = ImGui::GetIO();
            io.IniFilename = "Editor/DefaultLayout.ini";

            {
                ImFontConfig config;
                config.PixelSnapH = true;

                const std::filesystem::path filepath = FileSystem::EngineAssetDirectory() / "Fonts/Roboto-Regular.ttf";

                BF_CORE_ASSERT(
                    FileSystem::Exists(filepath),
                    "Renderer::Renderer: Font file does not exist: %s",
                    filepath.c_str()
                );

                io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 14.0f, &config);
            }

            {
                ImFontConfig config;
                config.PixelSnapH = true;

                static const ImWchar iconRanges[] = { 0xf000, 0xf8ff, 0 };

                const std::filesystem::path filepath = FileSystem::EngineAssetDirectory() / "Fonts/Font_Awesome_7_Free-Solid-900.otf";
                BF_CORE_ASSERT(std::filesystem::exists(filepath), "Renderer::Renderer: Font file does not exist: %s", filepath.c_str());

                io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 9.0f, &config, iconRanges);
                io.Fonts->AddFontFromFileTTF(filepath.string().c_str(), 128.0f, &config, iconRanges);
            }

            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
            ImGui_ImplGlfw_InitForOther(Application::Get().GetWindow().GLFWWindow(), true);

            ImGui_ImplDX12_InitInfo init_info{};
            init_info.Device = D3D12API()->Device();
            init_info.NumFramesInFlight = NUM_RENDER_BUFFERS;
            init_info.RTVFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
            init_info.SrvDescriptorHeap = D3D12API()->DescriptorAllocatorSrvCbvUav()->Heap().Get();
            init_info.CommandQueue = D3D12API()->Queue(QueueType::Direct)->D3D12Queue();

            init_info.SrvDescriptorAllocFn =
                [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu)
                {
                    const uint32_t handle = D3D12API()->DescriptorAllocatorSrvCbvUav()->Allocate();
                    *cpu = D3D12API()->DescriptorAllocatorSrvCbvUav()->CpuHandleFromHandle(handle);
                    *gpu = D3D12API()->DescriptorAllocatorSrvCbvUav()->GpuHandleFromHandle(handle);
                };

            init_info.SrvDescriptorFreeFn =
                [](ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE gpu)
                {
                    const uint32_t handle = D3D12API()->DescriptorAllocatorSrvCbvUav()->HandleFromGpuHandle(gpu);
                    D3D12API()->DescriptorAllocatorSrvCbvUav()->FreeHandle(handle);
                };

            ImGui_ImplDX12_Init(&init_info);
        }

        ~ImGUIRenderer()
        {
            ImGui_ImplDX12_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
        }


        void Render(D3D12CommandList& cmdList, Texture& outputTexture)
        {
			ImGui_ImplDX12_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();
			ImGuizmo::BeginFrame();

            ImGUIBuildUI.Broadcast();
            
            ImGui::Render();

			RasterPassStartInfo passInfo;
			passInfo.RenderTarget = &outputTexture;
			passInfo.RenderTargetLoadOp = LoadOP::Load;
			cmdList.StartRenderPass(passInfo, "ImGUI Render");
			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), cmdList.List());
			cmdList.EndRenderPass();
        }

        void Present()
        {
            // Update ImGUI viewports outside of the screen.
            if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
            {
                ImGui::UpdatePlatformWindows();
                ImGui::RenderPlatformWindowsDefault();
            }
        }

        EventDispatcher<> ImGUIBuildUI;
    };
}