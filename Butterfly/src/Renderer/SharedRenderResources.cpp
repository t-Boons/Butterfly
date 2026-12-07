#include "Renderer/SharedRenderResources.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Renderer/Renderer.hpp"
#include "Core/GraphicsSystem.hpp"
#include "Core/FileSystem.hpp"
#include "Core/Application.hpp"

namespace Butterfly
{
    SharedRenderResources::SharedRenderResources(D3D12Device& device)
    {
        BF_CORE_LOG_INFO("Initializing SharedRenderResources");

        TextureDesc whiteTextureDesc;
        whiteTextureDesc.Width = 1;
        whiteTextureDesc.Height = 1;
        whiteTextureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        whiteTextureDesc.DebugName = "WhiteTexture";
        whiteTextureDesc.ViewTypes = TextureDesc::ViewType::ShaderResource;
        whiteTextureDesc.NumMips = 1;
        m_whiteTexture = D3D12Device::CreateTexture(whiteTextureDesc);

        const std::filesystem::path brdfLUTPath = FileSystem::EngineAssetDirectory() / "LUT/BRDFLUT.bin";
        const std::vector<uint8_t> pixels = FileSystem::ReadBinary(brdfLUTPath);

		TextureDesc brdfLUTDesc;
		brdfLUTDesc.Width = 256;
		brdfLUTDesc.Height = 256;
		brdfLUTDesc.DebugName = "BRDFLUT";
		brdfLUTDesc.ViewTypes = TextureDesc::ViewType::ShaderResource;
		brdfLUTDesc.Format = DXGI_FORMAT_R16G16_FLOAT;
		brdfLUTDesc.NumMips = 1;

        m_brdfLUT = D3D12Device::CreateTexture(brdfLUTDesc);

		StagingTextureBufferDesc stagingDesc;
		stagingDesc.Data = pixels;
		stagingDesc.GenerateMips = false;
		stagingDesc.Destination = m_brdfLUT;
		D3D12Device::UploadTextureStagingData(stagingDesc);
    }

    SharedRenderResources::~SharedRenderResources()
    {
        BF_CORE_LOG_INFO("Destroying SharedRenderResources");
        m_whiteTexture.reset();
        m_brdfLUT.reset();
    }

    SharedRenderResources& SharedRenderResources::Get()
    {
        return Application::Get().GetGraphicsSystem().GetSharedRenderResources();
    }
}
