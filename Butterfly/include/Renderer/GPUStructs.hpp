#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    namespace GPUStructs
	{
		struct SceneData
		{
			int MeshBuffer;
			int NumMeshes;

			int ModelBuffer;
			int NumModels;

			int LightBuffer;
			int NumLights;

			int MaterialBuffer;
			int NumMaterials;

			int ReflectionProbeBuffer;
			int NumReflectionProbes;
		};

		struct alignas(16) CameraData
		{
			glm::mat4 ViewProjection;
			glm::mat4 InverseProjection;
			glm::mat4 InverseView;
			glm::vec3 CameraPosition;
			float Near;
			float Far;
		};

		struct ViewData
		{
			int ShadowMapBuffer;
			int NumShadowMaps;

			int ReflectionProbeModelIndicesBuffer;
			int NumReflectionProbeModelIndices;

			CameraData Camera;
		};
		// HLSL starts the nested struct on a new constant-buffer register.
		static_assert(offsetof(ViewData, Camera) == 16);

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

		struct Light
		{
			uint32_t Type;
			glm::vec3 Color;
			glm::vec3 Position;
			glm::vec3 Direction;
			float Range;
			float InnerConeAngleCos;
			float OuterConeAngleCos;
			int ShadowMapIndex;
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
			glm::vec3 Position;
			int ColorTextureIndex;
			int IrradianceTextureIndex;
			int PrefilterTextureIndex;
		};

		struct ReflectionProbeModelIndices
		{
			std::array<int, 2> ReflectionProbeIndices;
		};
	}
}
