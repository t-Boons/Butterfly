#pragma once
#include "Core/Common.hpp"
#include "Asset/AssetTypes.hpp"
#include "Renderer/LightType.hpp"

namespace Butterfly
{
    struct ModelProxy
	{
		MeshAsset* Mesh;
		glm::mat4 ModelMatrix;
		entt::entity Entity;
		AABB WorldBounds;
	};

    struct EnviromentProxy
    {
        enum class Source { None, HDRI, Cubemap } Type = Source::None;
        AssetHandle<TextureAsset> HDRI;
        std::array<AssetHandle<TextureAsset>, 6> Faces;

		bool operator ==(const EnviromentProxy& other) const = default;
    };

	struct LightProxy
	{
		UUID LightEntityID;

		LightType Type;
		glm::vec3 Color;
		glm::vec3 Position;
		glm::vec3 Direction;
		float Range;
		float InnerConeAngleCos;
		float OuterConeAngleCos;

		uint32_t ShadowResolution;
		bool CastShadows;
		int NumCascades;
		std::array<float, 4> CascadeSplits = { 10, 30, 60, 90 };
	};

	struct RenderProxy
	{
		MeshAsset* MeshAsset;
		MeshAsset::SubMesh SubMesh;
		entt::entity Entity;
		int ModelDataArrayIndex;
		AABB WorldBounds;
	};

	struct ReflectionProbeProxy
	{
		static constexpr float NearPlane = 0.01f;
		static constexpr float FarPlane = 100.0f;

		UUID ReflectionProbeEntityID;
		glm::vec3 Position;
		AABB WorldBounds;
		uint32_t Resolution;
		bool IsRealtime;
	};
}