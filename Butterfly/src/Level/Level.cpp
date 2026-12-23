#include "Level/Level.hpp"
#include "Level/Registry/PendingDestroyComponent.hpp"
#include "Level/Registry/IDComponent.hpp"
#include "Level/Registry/NameComponent.hpp"
#include "Level/Registry/TransformComponent.hpp"
#include "Serialization/ENTT/ComponentRegistry.hpp"
#include "Core/Window.hpp"
#include "Renderer/ForwardRenderer.hpp"
#include "Renderer/Renderer.hpp"

#include "Core/Application.hpp"
#include "Asset/AssetManager.hpp"

#include "Level/Entity.hpp"

#include "Core/FileSystem.hpp"

#include "Renderer/Scene.hpp"


namespace Butterfly
{
	PendingDestroyComponent::PendingDestroyComponent(Entity)
	{
	}

	Level::Level()
	{
		BF_CORE_LOG_INFO("Creating Level");
		m_scene = MakeScope<LevelScene>(*this);
	}

	Level::~Level()
	{
		BF_CORE_LOG_INFO("Destructing Level: %s", m_name.c_str());

		m_registry.clear();
		m_scene.reset();
	}

	Entity Level::FindEntityByName(const std::string& name)
	{
		auto view = m_registry.view<NameComponent>();
		for (auto entity : view)
		{
			const auto& nameComponent = view.get<NameComponent>(entity);
			if (nameComponent.Name == name)
			{
				return Entity(entity);
			}
		}
		return Entity(entt::null);
	}

	entt::entity Level::CreateEntity(const std::string &name)
	{
		BF_PROFILE_EVENT()

		// Add the entity to the registry and add the required components.
		entt::entity entity = m_registry.create();

		IDComponent &id = AddComponent<IDComponent>(entity);
		id.EntityUUID = UUID::Generate();

		TransformComponent &tr = AddComponent<TransformComponent>(entity);

		// Attach it to the level root.
		if (m_rootEntity != entt::null)
		{
			TransformComponent &rootTransform = m_registry.get<TransformComponent>(m_rootEntity);
			rootTransform.Attach(tr);
		}

		// Make sure there are no duplicate names in the level, if there are, append a number to the end of the name.

		std::string newEntityName = name;

		bool duplicateNameFound = true;
		while (duplicateNameFound)
		{
			duplicateNameFound = false;
			for (const auto &[entityName, existingNameComponent] : m_registry.view<NameComponent>().each())
			{
				if (newEntityName == existingNameComponent.Name)
				{
					newEntityName = IterateDuplicateName(existingNameComponent.Name);
					duplicateNameFound = true;
					break;
				}
			}
		}

		NameComponent &nameComponent = AddComponent<NameComponent>(entity);
		nameComponent.Tag = "Untagged";
		nameComponent.Name = newEntityName;

		return entity;
	}

	std::string Level::Serialize(const Level& level)
	{
		BF_PROFILE_EVENT()

		BF_CORE_LOG_INFO("Serializing Level: %s", level.m_name.c_str());

		YAML::Node root;
		YAML::Node entitiesNode;

		const auto view = level.m_registry.view<IDComponent>();

		for (auto entity : view)
		{
			YAML::Node entityNode;
			YAML::Node entityDataNode = entityNode["Entity"];
			ComponentRegistry::SerializeComponents(entityDataNode, level.m_registry, entity);

			entitiesNode.push_back(entityNode);
		}

		root["Level"] = entitiesNode;

		YAML::Emitter out;
		out << root;
		return out.c_str();
	}

	RefPtr<Level> Level::DeserializeFromFilePath(const std::filesystem::path& filePath)
	{
		BF_PROFILE_EVENT()

		return Deserialize(filePath.stem().string(), FileSystem::ReadText(filePath));
	}

	RefPtr<Level> Level::Deserialize(const std::string& name, const std::string& text)
	{
		BF_PROFILE_EVENT()

		RefPtr<Level> out = MakeRef<Level>();
		YAML::Node node = YAML::Load(text);
		YAML::Node level = node["Level"];
		out->m_registry.clear();
		
		out->m_name = name;
		BF_CORE_LOG_INFO("Deserializing Level: %s", out->m_name.c_str());

		for (const auto& entityNode : level)
		{
			entt::entity entity = out->m_registry.create();

			ComponentRegistry::DeserializeComponents(entityNode["Entity"], out->m_registry, entity);
		}

		for (const auto& [entity, transform] : out->m_registry.view<TransformComponent>().each())
		{
			transform.ValidateAfterDeserialization(*out);
		}

		// Find the root entity (the one without a parent) and set it as the level's root entity.
		for (const auto& [entity, transform] : out->m_registry.view<TransformComponent>().each())
		{
			if (!transform.GetParent())
			{
				out->m_rootEntity = entity;
				break;
			}
		}
		return out;
	}

	void Level::CloneTo(Level& destination) const
	{
		BF_CORE_LOG_INFO("Cloning Level: %s", m_name.c_str());

		const entt::registry& source = m_registry;
		entt::registry& target = destination.m_registry;

		target.clear();

		for (const auto& [src] : source.storage<entt::entity>()->each())
		{
			entt::entity dst = target.create(src);

			ComponentRegistry::RunOnAllComponents([&]<typename T>()
			{
				if (source.all_of<T>(src))
				{
					target.emplace_or_replace<T>(dst, source.get<T>(src));
				}
			});
		}

		destination.m_rootEntity = m_rootEntity;
	}



	LevelManager::LevelManager()
	{
		BF_CORE_LOG_INFO("Initializing Level Manager");

		ScopePtr<Level> emptyLevel = MakeScope<Level>();
		emptyLevel->m_rootEntity = emptyLevel->CreateEntity("Root");
		emptyLevel->m_name = "New Level";
		SetActiveLevel(std::move(emptyLevel));
	}

	LevelManager::~LevelManager()
	{
		BF_CORE_LOG_INFO("Shutting down Level Manager");
		m_activeLevel.reset();
	}

	void LevelManager::SaveCurrentLevel()
	{
		BF_PROFILE_EVENT()

		AssetFileMetadata meta;
		Application::Get().GetAssetManager().GetAssetRegistry().OverwriteFile(m_activeLevel->GetName(), BF_BFLEVEL_FILE_EXTENTION, Level::Serialize(*m_activeLevel), meta);
	}

	void LevelManager::SaveCopyOfCurrentLevel()
	{
		BF_PROFILE_EVENT()

		AssetFileMetadata meta;
		Application::Get().GetAssetManager().GetAssetRegistry().NewFile(m_activeLevel->GetName(), BF_BFLEVEL_FILE_EXTENTION, Level::Serialize(*m_activeLevel), meta);
	}

	void LevelManager::SetActiveLevel(RefPtr<Level> level)
	{
		BF_PROFILE_EVENT()

		m_queuedLevel = level;
	}

	void LevelManager::Tick()
	{
		BF_PROFILE_EVENT()

		if(m_queuedLevel)
		{
			if(m_activeLevel)
			{
				Application::Get().GetRenderer().GetForwardRenderer().UnRegisterScene(m_activeLevel->m_scene.get());
			}

			m_activeLevel = std::move(m_queuedLevel);
			m_queuedLevel = nullptr;

			Application::Get().GetRenderer().GetForwardRenderer().RegisterScene(m_activeLevel->m_scene.get());
			Application::Get().GetWindow().SetWindowTitle("Butterfly Editor - " + m_activeLevel->GetName());
		}

		DestroyPendingEntities();
	}

	void LevelManager::DestroyChildren(entt::entity entity)
	{
		BF_PROFILE_EVENT()

		TransformComponent& tr = m_activeLevel->m_registry.get<TransformComponent>(entity);

		const uint32_t numChildren = tr.GetNumChildren();

		for (uint32_t i = 0; i < numChildren; ++i)
		{
			DestroyChildren(tr.GetChild(i).GetHandle());
		}

		tr.DetachParent();
		m_activeLevel->m_registry.destroy(entity);
	}
		
	void LevelManager::DestroyPendingEntities()
	{
		BF_PROFILE_EVENT()

		auto view = m_activeLevel->m_registry.view<PendingDestroyComponent>();

		bool rootEntityPendingDestroy = false;
		for (auto& entity : view)
		{
			if (entity == m_activeLevel->m_rootEntity)
			{
				rootEntityPendingDestroy = true;
				BF_CORE_LOG_ERROR("LevelManager::DestroyPendingEntities: Cannot destroy root entity");
				continue;
			}
			DestroyChildren(entity);
		}

		if (rootEntityPendingDestroy)
		{
			m_activeLevel->m_registry.remove<PendingDestroyComponent>(m_activeLevel->m_rootEntity);
		}
	}

	entt::entity LevelManager::CreateEntity(const std::string& name)
	{
		BF_PROFILE_EVENT()
		return m_activeLevel->CreateEntity(name);
	}
}
