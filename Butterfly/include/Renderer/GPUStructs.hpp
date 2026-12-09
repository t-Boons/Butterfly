#pragma once
#include "Core/Common.hpp"

#include "Asset/AssetTypes.hpp"

namespace Butterfly
{
    namespace GPUStructs
	{
		struct FrameData
		{
			int MeshBuffer;
			int NumMeshes;

			int ModelBuffer;
			int NumModels;

			int LightBuffer;
			int NumLights;

			int ShadowMapBuffer;
			int NumShadowMaps;

			int MaterialBuffer;
			int NumMaterials;

			int ReflectionProbeBuffer;
			int NumReflectionProbes;
			
			int CameraConstantData;
		};

		struct Mesh
		{
			int PositionBuffer = -1;
			int NormalBuffer = -1;
			int TangentBuffer = -1;
			int UVBuffer = -1;
		};

		struct Model
		{
			glm::mat4 ModelMatrix;
			glm::mat4 InverseModelMatrix;
			glm::mat4 NormalMatrix;

			glm::vec4 SDFBoundsMin;
			glm::vec4 SDFBoundsSize;
			glm::vec4 SDFResolution;

			int SDFTextureIndex;
		};

		struct CameraData
		{
			glm::mat4 ViewProjection;
			glm::mat4 InverseProjection;
			glm::mat4 InverseView;
			glm::vec3 CameraPosition;
			float Near;
			float Far;
		};

		struct Light
		{
			uint32_t Type;
			glm::vec3 Color;
			glm::vec3 Position;
			glm::vec3 Direction;
			float Range;
			float InnerConeAngleCos;
			float OuterConeAngleCos;
		};

		struct DebugLine
		{
			glm::vec3 Position;
			glm::vec4 Color;
		};

		struct ReflectionProbe
		{
			std::array<glm::mat4, 6> ViewProjection;
			glm::vec3 Min;
			glm::vec3 Max;
			int ColorTextureIndex;
			int IrradianceTextureIndex;
			int PrefilterTextureIndex;
		};
	}

    struct MeshObject
	{
		MeshAsset* Mesh;
		glm::mat4 Transform;
		entt::entity Entity;
	};

    struct EnviromentObject
    {
        enum class Source { None, HDRI, Cubemap } Type = Source::None;
        AssetHandle<TextureAsset> HDRI;
        std::array<AssetHandle<TextureAsset>, 6> Faces;

		bool operator ==(const EnviromentObject& other) const = default;
    };

	struct LightObject
	{
		UUID LightEntityID;

		uint32_t Type;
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

	struct RenderObject
	{
		MeshAsset* MeshAsset;
		MeshAsset::SubMesh SubMesh;
		entt::entity Entity;
		int ModelDataArrayIndex;
	};

	struct ReflectionProbeObject
	{
		UUID ReflectionProbeEntityID;

		glm::vec3 Center;
		AABB WorldBounds;
		uint32_t Resolution;
		bool IsRealtime;
	};
}