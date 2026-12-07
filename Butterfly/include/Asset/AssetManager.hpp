#pragma once
#include "Core/Common.hpp"
#include "Asset.hpp"
#include "Asset/Importer/AssetImporter.hpp"
#include "Core/EventDispatcher.hpp"
#include "Asset/AssetRegistry.hpp"

namespace Butterfly
{
    struct AssetEvent
    {
        AssetType Type;
		UUID ID;
    };

    template<typename T>
    struct AssetHandle;

    class AssetManager : public NonCopyableNonMoveable
    {
    public:
        AssetManager();
        ~AssetManager();

        void Tick();

        AssetRegistry& GetAssetRegistry() { return *m_assetRegistry; }

        template<typename T>
        T* Resolve(const AssetHandle<T>& handle) const;

        template<typename T>
		T* ResolveWeak(const UUID& uuid) const;


        template<typename T>
        bool Acquire(const UUID& id, AssetHandle<T>& ret);

        const std::vector<ScopePtr<IAssetImporter>>& GetImporters() const { return s_importers; }

        void GarbageCollect();

		template<typename T>
        AssetHandle<T> AddAssetEntry(AssetEntry entry);

		void RemoveAssetEntry(const UUID& id);

		bool AssetEntryExists(const UUID& id) const;

        template<typename T>
        IAssetImporter* GetImporter(const std::filesystem::path& filePath) const;

        IAssetImporter* GetImporterForExtention(const std::string& fileExtention) const;

		void GetAllAssetsOfType(const AssetType& type, std::vector<UUID>& out) const;

		EventDispatcher<AssetEvent>& OnAssetAddedEvent() { return m_onAssetAdded; }
		EventDispatcher<AssetEvent>& OnAssetRemovedEvent() { return m_onAssetRemoved; }

        void FlushCompletely();

    private:
        bool LoadSourceFile(const AssetMetadata& meta);

        template<typename T>
        friend class AssetHandle;


        template<typename T>
        friend class ImporterRegistrar;

        template<typename T>
        static void RegisterImporter()
        {
            BF_CORE_LOG_INFO("Registering Asset Importer: %s", typeid(T).name());
            s_importers.push_back(MakeScope<T>());
        }

        void AddRef(const UUID& id);
        void SubtractRef(const UUID& id);

        inline static std::vector<ScopePtr<IAssetImporter>> s_importers;
        ScopePtr<AssetRegistry> m_assetRegistry;
        std::unordered_map<UUID, AssetEntry> m_entries;

        uint32_t m_tickCounter = 0;
		EventDispatcher<AssetEvent> m_onAssetAdded;
		EventDispatcher<AssetEvent> m_onAssetRemoved;
    };



    template<typename T>
    inline T* AssetManager::Resolve(const AssetHandle<T>& handle) const
    {
        BF_PROFILE_EVENT();

        auto it = m_entries.find(handle.GetID());
        if (it != m_entries.end())
        {
			return static_cast<T*>(it->second.Data.get());
        }
        return nullptr;
    }

    template<typename T>
    inline T* AssetManager::ResolveWeak(const UUID& uuid) const
    {
        BF_PROFILE_EVENT();

        auto it = m_entries.find(uuid);
        if (it != m_entries.end())
        {
            return static_cast<T*>(it->second.Data.get());
        }
        return nullptr;
    }

    template<typename T>
    inline bool AssetManager::Acquire(const UUID& id, AssetHandle<T>& ret)
    {
        BF_PROFILE_EVENT();

        if (!id.Valid())
        {
            BF_CORE_LOG_ERROR("AssetManager::Acquire: Invalid UUID");
            return false;
        }

		// Asset is already loaded, return the handle.
		auto it = m_entries.find(id);
        if (it != m_entries.end())
        {
			BF_CORE_LOG_TRACE("Asset with ID: %s is already loaded, returning handle", id.ToString().c_str());
            ret = AssetHandle<T>(this, id);
            return true;
        }

        AssetMetadata meta;

        if (!m_assetRegistry->FindAsset(id, meta))
        {
            BF_CORE_LOG_ERROR("Meta for ID: %s cannot be found", id.ToString().c_str());
            return false;
        }

        if(meta.Type != T::Type())
        {
            BF_CORE_LOG_ERROR("Meta for ID: %s is not of type: %s", id.ToString().c_str(), typeid(T).name());
            return false;
        }

		BF_CORE_LOG_INFO("Loading asset with ID: %s", id.ToString().c_str());
        LoadSourceFile(meta);
		BF_CORE_LOG_INFO("Asset loaded with ID: %s", id.ToString().c_str());

        BF_CORE_ASSERT(m_entries.find(id) != m_entries.end(), "Asset does not exist in the asset entries.");

        ret = AssetHandle<T>(this, id);
        return true;
    }

    template<typename T>
    inline AssetHandle<T> AssetManager::AddAssetEntry(AssetEntry entry)
    {   
        BF_PROFILE_EVENT();

		auto it = m_entries.find(entry.ID);
        if(it == m_entries.end())
        {
			m_onAssetAdded.Broadcast({entry.Type, entry.ID});
            BF_CORE_LOG_TRACE("Adding asset entry of type %s with ID: %s", entry.Type.TypeName().data(), entry.ID.ToString().c_str());
            const UUID id = entry.ID;
            m_entries[id] = std::move(entry);
            return AssetHandle<T>(this, id);
        }

        BF_CORE_LOG_WARN("Asset with ID: %s already exists", entry.ID.ToString().c_str());
        return AssetHandle<T>(this, entry.ID);
    }

    template<typename T>
    inline IAssetImporter* AssetManager::GetImporter(const std::filesystem::path& filePath) const
    {
        BF_PROFILE_EVENT();

        for (auto& im : s_importers)
        {
            if (im->CanImport(filePath.extension().string()) && im->CanImportType(typeid(T)))
            {
                return im.get();
            }
        }
        return nullptr;
    }
}
