#include "Asset/Importer/ImageImporter.hpp"
#include "Asset/AssetTypes.hpp"
#include "Renderer/D3D12/D3D12Texture.hpp"
#include "Renderer/StagingBuffer.hpp"
#include "stbimage/stb_image.h"
#include "Core/Application.hpp"
#include "Renderer/Renderer.hpp"
#include "Renderer/StagingBuffer.hpp"

namespace Butterfly
{
	BF_REGISTER_ASSET_IMPORTER(ImageImporter);

	bool ImageImporter::CanImport(const std::string& fileExtention) const
	{
		std::string extension = fileExtention;
		std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
		return extension == ".jpg" ||
			   extension == ".jpeg"||
			   extension == ".png" ||
			   extension == ".tga" ||
			   extension == ".bmp" ||
			   extension == ".psd" ||
			   extension == ".hdr";
	}

	bool ImageImporter::CanImportType(const AssetType& type) const
	{
		return type == TextureAsset::Type();
	}

	bool ImageImporter::Import(const AssetFileMetadata& meta, AssetManager& manager) const
	{
		TextureDesc textureDesc;
		int channels, width, height = 0;
		bool hdr = stbi_is_hdr(meta.Path.string().c_str());
		bool bit16 = stbi_is_16_bit(meta.Path.string().c_str());


		DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
		void* pixels = nullptr;
		if (hdr)
		{
			pixels = stbi_loadf(meta.Path.string().c_str(), &width, &height, &channels, 4);
			format = DXGI_FORMAT_R32G32B32A32_FLOAT;
		}
		else if (bit16)
		{
			pixels = stbi_load_16(meta.Path.string().c_str(), &width, &height, &channels, 4);
			format = DXGI_FORMAT_R16G16B16A16_UNORM;
		}
		else
		{

			pixels = stbi_load(meta.Path.string().c_str(), &width, &height, &channels, 4);
			format = DXGI_FORMAT_R8G8B8A8_UNORM;
		}

		if (!pixels)
		{
			const char* reason = stbi_failure_reason();
			BF_CORE_LOG_ERROR("Failed to load image: %s", reason);
			return false;
		}

		textureDesc.Width = static_cast<uint32_t>(width);
		textureDesc.Height = static_cast<uint32_t>(height);
		textureDesc.DebugName = std::filesystem::path(meta.Path).filename().string();
		textureDesc.ViewTypes = TextureDesc::ViewType::ShaderResource;
		textureDesc.Format = format;
		textureDesc.NumMips = BF_ALL; // Generate all mips

		RefPtr<TextureAsset> textureAsset = MakeRef<TextureAsset>();
		textureAsset->Texture = MakeRef<Texture>(D3D12Device::Get(), textureDesc);

		const uint32_t dataSize = static_cast<uint32_t>(width) * static_cast<uint32_t>(height) * GetBytesPerPixel(format);
		
		StagingTextureBufferDesc stagingDesc;
		uint8_t* data = static_cast<uint8_t*>(pixels);
		stagingDesc.Data = std::vector<uint8_t>(data, data + dataSize);
		stagingDesc.GenerateMips = true;
		stagingDesc.Destination = textureAsset->Texture;
		StagingTextureBuffer::Upload(D3D12Device::Get(), stagingDesc);

		manager.AddAssetEntry<TextureAsset>(AssetEntry{ meta.RootAssetID, TextureAsset::Type(), StaticCastRef<void>(textureAsset) });

		stbi_image_free(pixels);
		return true;
	}

	bool ImageImporter::CreateMeta(const std::filesystem::path& file, AssetFileMetadata& meta) const
	{
		meta.SourceFileID = UUID::Generate();
		meta.Path = file;

		const auto uuid = UUID::Generate();
		meta.RootAssetID = uuid;
		meta.Assets[uuid] = AssetMetadata{ meta.SourceFileID, file.filename().string(), TextureAsset::Type(), uuid };

		meta.SyncSourceFileIDWithAssets();
		return true;
	}
}
