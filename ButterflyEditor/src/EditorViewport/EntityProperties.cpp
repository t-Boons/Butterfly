#include "EditorViewport/EntityProperties.hpp"
#include "EditorViewport/EditorViewport.hpp"
#include "Core/EditorApplication.hpp"
#include "ImGui/ImGuiHelpers.hpp"
#include "ImGui/FontAwesomeIcons.hpp"

namespace Butterfly
{
    static bool DrawQuaternionControl(const char* label, glm::quat& rotation)
    {
        glm::vec3 eulerAngles = glm::degrees(glm::eulerAngles(rotation));
        if (!ImGUIHelpers::DrawVec3Control(label, eulerAngles))
        {
            return false;
        }

        rotation = glm::quat(glm::radians(eulerAngles));
        return true;
    }

    template<typename T>
    static bool DrawVectorControl(const char* label, std::vector<T>& values, const T& defaultValue)
    {
        if (!ImGui::TreeNodeEx("##Array", ImGuiTreeNodeFlags_DefaultOpen, "%s (%zu)", label, values.size()))
        {
            return false;
        }

        bool changed = false;
        size_t removeIndex = values.size();
        for (size_t index = 0; index < values.size(); ++index)
        {
            ImGui::PushID(static_cast<int>(index));
            ImGui::Text("[%zu]", index);
            ImGui::SameLine();
            if (ImGui::SmallButton("Remove"))
            {
                removeIndex = index;
            }

            if constexpr (std::is_same_v<T, glm::quat>)
            {
                changed |= DrawQuaternionControl("Value", values[index]);
            }
            else
            {
                changed |= ImGUIHelpers::DrawVec3Control("Value", values[index]);
            }

            ImGui::PopID();
        }

        if (removeIndex < values.size())
        {
            values.erase(values.begin() + static_cast<std::ptrdiff_t>(removeIndex));
            changed = true;
        }

        if (ImGui::SmallButton("Add"))
        {
            values.push_back(defaultValue);
            changed = true;
        }

        ImGui::TreePop();
        return changed;
    }


    bool InspectorValue(const entt::meta_data& data, auto& component, entt::meta_any& value, const char* name)
    {
        const entt::meta_type& type = value.type();
		const ComponentProperties& props = GetProperties(data.custom());

        if (type == entt::resolve<std::string>())
        {
            std::string s = value.cast<std::string>();

            ImGui::TextUnformatted((std::string(name) + ": ").c_str());
            ImGui::SameLine();

            if (ImGui::InputText("##input", &s))
            {
                value = s;
                data.set(component, value);
                return true;
            }
			return true;
        }

        if (type == entt::resolve<glm::vec2>())
        {
            glm::vec2 v = value.cast<glm::vec2>();

            if (ImGUIHelpers::DrawVec2Control(name, v))
            {
                value = v;
                data.set(component, value);
                return true;
            }

            return true;
        }

        if (type == entt::resolve<glm::vec3>())
        {
            glm::vec3 v = value.cast<glm::vec3>();

			if(props.TryGetProperty<AsColor>())
			{
				if (ImGui::ColorPicker3(name, &v[0]))
				{
					value = v;
					data.set(component, value);
				}
				return true;
			}

            if (ImGUIHelpers::DrawVec3Control(name, v))
            {
                value = v;
                data.set(component, value);
            }

            return true;
        }

        if (type == entt::resolve<glm::quat>())
        {
            auto rotation = value.cast<glm::quat>();
            if (DrawQuaternionControl(name, rotation))
            {
                value = rotation;
                data.set(component, value);
            }

            return true;
        }

        if (type == entt::resolve<std::vector<glm::vec3>>())
        {
            auto& points = value.cast<std::vector<glm::vec3>&>();
            if (DrawVectorControl(name, points, glm::vec3(0.0f)))
            {
                data.set(component, value);
            }

            return true;
        }

        if (type == entt::resolve<std::vector<glm::quat>>())
        {
            auto& rotations = value.cast<std::vector<glm::quat>&>();
            const std::string label = std::string(name) + " (degrees)";
            if (DrawVectorControl(label.c_str(), rotations, glm::quat(1.0f, 0.0f, 0.0f, 0.0f)))
            {
                data.set(component, value);
            }

            return true;
        }


        if (type == entt::resolve<float>())
        {
            float v = value.cast<float>();

			if (const AsSlider* sliderProps = props.TryGetProperty<AsSlider>())
			{
				if (ImGUIHelpers::FloatSlider(name, v, sliderProps->GetMin(), sliderProps->GetMax()))
				{
					value = v;
					data.set(component, value);
				}
				return true;
			}

            if (ImGUIHelpers::FloatField(name, v))
            {
                value = v;
                data.set(component, value);
            }

            return true;
        }

        if (type == entt::resolve<bool>())
        {
            bool v = value.cast<bool>();

            if (ImGUIHelpers::LabelledCheckmark(name, &v))
            {
                value = v;
                data.set(component, value);
            }   

			return true;
        }

		if (type == entt::resolve<uint32_t>())
		{
			uint32_t v = value.cast<uint32_t>();

			if (const AsEnumSelector* enumSelectorProps = props.TryGetProperty<AsEnumSelector>())
			{
				if (v >= enumSelectorProps->GetEnumNames().size())
				{
					v = 0;
				}

				if (ImGUIHelpers::EnumSelector(name, enumSelectorProps->GetEnumNames(), v))
				{
					value = v;
					data.set(component, value);
				}
				return true;
			}

			if (ImGui::InputScalar(name, ImGuiDataType_U32, &v))
			{
				value = v;
				data.set(component, value);
			}

			return true;
		}

		if (type == entt::resolve<UUID>())
		{
			AsAssetSelector* assetSelectorProps = GetProperties(data.custom()).TryGetProperty<AsAssetSelector>();

			std::string assetName = "";
			const UUID& uuid = value.cast<UUID>();
            if (uuid)
            {
                AssetMetadata meta;
                Application::Get().GetAssetManager().GetAssetRegistry().FindAsset(uuid, meta);
                assetName = meta.Name;
            }

			bool droppedNewReference = false;
			UUID newReference;
			ImGUIHelpers::AssetReferenceField(name, assetSelectorProps->Type.GetTypeName(), assetName.c_str(), uuid.Valid(), droppedNewReference, newReference);
			if (droppedNewReference)
			{
				AssetMetadata meta;
				Application::Get().GetAssetManager().GetAssetRegistry().FindAsset(newReference, meta);

				if (meta.Type != assetSelectorProps->Type)
				{
					return true;
				}

				value = newReference;
				data.set(component, value);
			}

			return true;
		}


        return false;
    }

	EntityProperties::EntityProperties()
	{
	}

	EntityProperties::~EntityProperties()
	{
	}

	void EntityProperties::OnTick()
	{
	}

	void EntityProperties::OnRenderImGUI()
	{
		ImGui::Begin("Properties");

		Entity& selectedEntity = EditorApplication::Get().GetEditorViewport().m_selectedEntity;

		if (!selectedEntity)
		{
			ImGui::End();
			return;
		}

		ComponentRegistry::RunOnAllComponents([&]<typename T>()
		{
			if (!selectedEntity.HasComponent<T>())
			{
				return;
			}

			T& component = selectedEntity.GetComponent<T>();
			entt::meta_type type = entt::resolve<T>();

			if (!GetProperties(type.custom()).TryGetProperty<InspectComponent>())
			{
				return;
			}

			const std::string_view componentName = type.name();

			if (ImGui::CollapsingHeader(componentName.data(), ImGuiTreeNodeFlags_DefaultOpen))
			{
				ImGui::PushID(componentName.data());

				if (!GetProperties(type.custom()).TryGetProperty<NonDeletableComponent>())
				{
					if (ImGui::BeginPopupContextItem("ComponentContextMenu"))
					{
						if (ImGui::MenuItem("Delete Component"))
						{
							EditorApplication::Get().GetEditorViewport().RunBeforeImGuiRender([&selectedEntity]()
								{
									selectedEntity.RemoveComponent<T>();
								});
						}
						ImGui::EndPopup();
					}
				}
				for (const auto& [id, data] : type.data())
				{
					const auto props = GetProperties(data.custom());
					const InspectPropertyWithCondition<T>* inspectPropertyWithCondition = props.TryGetProperty<InspectPropertyWithCondition<T>>();
					const bool inspect = props.TryGetProperty<InspectProperty>() || (inspectPropertyWithCondition && inspectPropertyWithCondition->Condition(component));

					if(!inspect)
                    {
                        continue;
                    }

					const char* dataName = data.name().data();

					ImGui::PushID(dataName);
					entt::meta_any value = data.get(component);

					if(!InspectorValue(data, component, value, dataName))
                    {
						BF_CORE_LOG_CRITICAL("Failed to inspect property %s of component %s", dataName, componentName.data());
                    }

					ImGui::PopID();
				}

				ImGui::PopID();
			}
		});	

		ImGui::Dummy(ImVec2(0.0f, 10.0f));
		const ImVec2 size = ImGui::GetContentRegionAvail();
		if (ImGui::Button("Add Component", ImVec2(size.x, 20.0f)))
		{
			ImGui::OpenPopup("AddComponentPopup");
		}

		if (ImGui::BeginPopup("AddComponentPopup"))
		{
			ComponentRegistry::RunOnAllComponents([&]<typename T>()
			{
				if (!selectedEntity.HasComponent<T>())
				{
					const std::string_view componentName = entt::resolve<T>().name();
					if (ImGui::MenuItem(componentName.data()))
					{
						selectedEntity.AddComponent<T>();
						ImGui::CloseCurrentPopup();
					}
				}
			});

			ImGui::EndPopup();
		}

		ImGui::End();
	}
}