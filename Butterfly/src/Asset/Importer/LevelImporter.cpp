#include "Asset/Importer/LevelImporter.hpp"
#include "Asset/AssetHandle.hpp"
#include "Core/FileSystem.hpp"
#include "Level/Level.hpp"

#include <cctype>

namespace Butterfly
{
	bool LevelImporter::CanImport(const std::string& fileExtention) const
	{
		std::string extension = fileExtention;
		std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
		return extension == BF_BFLEVEL_FILE_EXTENTION;
	}

	bool LevelImporter::CanImportType(const AssetType& type) const
	{
		return type == Level::GetType();
	}

	bool LevelImporter::Import(const AssetFileMetadata& meta, AssetManager& manager) const
	{
		const std::string contents = FileSystem::ReadText(meta.Path);
		if (contents.empty())
		{
			return false;
		}

		// TODO Maybe load the levle here?

		manager.AddAssetEntry<Level>(AssetEntry{ meta.RootAssetID, Level::GetType(), nullptr });
		return true;
	}

	bool LevelImporter::CreateMeta(const std::filesystem::path& file, AssetFileMetadata& meta) const
	{
		meta.SourceFileID = UUID::Generate();
		meta.Path = file;

		const UUID uuid = UUID::Generate();
		meta.RootAssetID = uuid;
		meta.Assets[uuid] = AssetMetadata{ meta.SourceFileID, file.filename().string(), Level::GetType(), uuid };
		meta.SyncSourceFileIDWithAssets();
		return true;
	}
}
