#include "Asset/AssetManager.hpp"
#include "Asset/AssetRegistry.hpp"

#include "Asset/Importer/AssetImporter.hpp"
#include "Asset/Importer/GLTFImporter.hpp"
#include "Asset/Importer/OBJImporter.hpp"
#include "Asset/Importer/ImageImporter.hpp"
#include "Asset/Importer/LevelImporter.hpp"

namespace Butterfly
{
	AssetManager::AssetManager()
    {
		BF_CORE_LOG_INFO("Initializing Asset Manager");
		
		// Register importers
		s_importers.push_back(MakeScope<GLTFImporter>());
		s_importers.push_back(MakeScope<OBJImporter>());
		s_importers.push_back(MakeScope<ImageImporter>());
		s_importers.push_back(MakeScope<LevelImporter>());

		m_assetRegistry = MakeScope<AssetRegistry>(*this);
    }

	AssetManager::~AssetManager()
	{
		BF_CORE_LOG_INFO("Destructing Asset Manager");
		m_entries.clear();
	}

	void AssetManager::ShutDown()
	{
		BF_CORE_LOG_INFO("Shutting down Asset Manager");

		// Removes persistant assets manually.
		std::vector<UUID> toRemove;
		for (auto& [id, entry] : m_entries)
		{
			if(entry.Persistant)
			{
				toRemove.push_back(entry.ID);
			}
		}
		
		for (auto& id : toRemove)
		{
			RemoveAssetEntry(id);
		}


		// Garbage collect non-persistant assets with 0 references
		GarbageCollect();
	}

	void AssetManager::Tick()
	{
		if (m_tickCounter % 60 == 0)
		{
			GarbageCollect();
		}

		m_tickCounter++;
	}

	void AssetManager::GarbageCollect()
	{
		for (auto it = m_entries.begin(); it != m_entries.end();)
		{
			if (it->second.RefCount == 0 && !it->second.Persistant)
			{
				AssetMetadata meta;
				m_assetRegistry->FindAsset(it->second.ID, meta);
				BF_CORE_LOG_TRACE("Garbage collecting asset: %s (%s)", meta.Name.c_str(), it->first.ToString().c_str());
				RemoveAssetEntry(it->first);
				it = m_entries.begin(); // Reset iterator after removal
			}
			else
			{
				it++;
			}
		}
	}

	void AssetManager::AddRef(const UUID& id)
	{
		auto it = m_entries.find(id);
		BF_CORE_ASSERT(it != m_entries.end(), "Trying to add ref to non-existing asset");
		it->second.RefCount++;
	}

	void AssetManager::SubtractRef(const UUID& id)
	{
		auto it = m_entries.find(id);

		if(!it->second.Persistant)
		{
			BF_CORE_ASSERT(it != m_entries.end(), "Trying to subtract ref from non-existing asset");
			BF_CORE_ASSERT(it->second.RefCount > 0, "Trying to subtract ref from asset with 0 refs");
		}

		it->second.RefCount--;

		if (it->second.RefCount == 0 && !it->second.Persistant)
		{
			AssetMetadata meta;
			m_assetRegistry->FindAsset(id, meta);
			BF_CORE_LOG_TRACE("Asset: %s (%s) will be garbage collected", meta.Name.c_str(), id.ToString().c_str());
		}
	}

	IAssetImporter* AssetManager::GetImporterForExtention(const std::string& fileExtention) const
	{
		for (auto& im : s_importers)
		{
			if (im->CanImport(fileExtention))
			{
				return im.get();
			}
		}
		return nullptr;
	}

	bool AssetManager::AssetEntryExists(const UUID& id) const
	{
		return m_entries.find(id) != m_entries.end();
	}

	bool AssetManager::LoadSourceFile(const AssetMetadata& meta)
	{
		AssetFileMetadata fileMeta;
		m_assetRegistry->FindFile(meta.SourceFileID, fileMeta);

		IAssetImporter* importer = GetImporterForExtention(fileMeta.Path.extension().string());

		if (!importer)
		{
			BF_CORE_LOG_ERROR("No Importer found for filetype: %s", fileMeta.Path.extension().string().c_str());
			return false;
		}

		if (!importer->Import(fileMeta, *this))
		{
			BF_CORE_LOG_ERROR("Import for ID failed: %s", meta.SourceFileID.ToString().c_str());
			return false;
		}

		return true;
	}

	void AssetManager::RemoveAssetEntry(const UUID& id)
	{
		auto it = m_entries.find(id);
		if (it != m_entries.end())
		{
			m_onAssetRemoved.Broadcast({ it->second.Type, it->first });
			m_entries.erase(it);
		}
		else
		{
			BF_CORE_LOG_WARN("Trying to remove non-existing asset entry with ID: %s", id.ToString().c_str());
		}
	}

	void AssetManager::GetAllAssetsOfType(const AssetType& type, std::vector<UUID>& out) const
	{
		for (const auto& [id, entry] : m_entries)
		{
			if (entry.Type == type)
			{
				out.push_back(id);
			}
		}
	}
}
