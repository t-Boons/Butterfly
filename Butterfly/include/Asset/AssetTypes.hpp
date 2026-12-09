#pragma once
#include "Core/Common.hpp"
#include "Renderer/D3D12/D3D12Api.hpp"
#include "Asset/AssetHandle.hpp"
#include "Math/AABB.hpp"

namespace Butterfly
{
	struct MaterialAsset;
	struct Texture;
	struct SDF;

	struct MeshAsset
	{
		inline static const AssetType GetType() { return { "Mesh" }; }

		std::string Name;

		std::vector<glm::vec3> Positions;
		std::vector<glm::vec3> Normals;
		std::vector<glm::vec2> UVs;
		std::vector<glm::vec4> Tangents;
		std::vector<uint32_t> Indices;

		ScopePtr<StructuredBuffer> GPUPositions;
		ScopePtr<StructuredBuffer> GPUNormals;
		ScopePtr<StructuredBuffer> GPUTangents;
		ScopePtr<StructuredBuffer> GPUUVs;
		ScopePtr<IndexBuffer> GPUIndices;



		class SubMesh
		{
		public:
			uint32_t IndexOffset;
			uint32_t IndexCount;
			AssetHandle<MaterialAsset> Material;
			AABB SubBounds;
		};

		void GenerateSubMeshBounds();

		const std::vector<SubMesh>& GetSubMeshes() const { return m_subMeshes; }
		void AddSubMesh(const SubMesh& subMesh) { m_subMeshes.push_back(subMesh); }

		AABB GetBounds() const { return m_meshBounds; }
		const SDF* GetSDF() const { return m_sdf.get(); }

		void LoadToGPU();

	private:
		std::vector<SubMesh> m_subMeshes;
		AABB m_meshBounds;

		bool m_gpuLoaded = false;
		bool m_createSDF = false;
		ScopePtr<SDF> m_sdf;
	};

	struct SDF
	{
	public:
		void GenerateSDF(const std::vector<glm::vec3>& positions, const std::vector<uint32_t>& indices, const std::vector<MeshAsset::SubMesh>& subMeshes, const AABB& meshBounds);

		Texture* GetSDFTexture() const { return m_sdf.get(); }
		const glm::vec3& GetSDFResolution() const { return m_sdfResolution; }
		const AABB& GetSDFBounds() const { return m_sdfBounds; }

	private:
		ScopePtr<Texture> m_sdf;
		glm::vec3 m_sdfResolution;
		AABB m_sdfBounds;
	};


	struct TextureAsset
	{
		inline static const AssetType GetType() { return { "Texture" }; }
		RefPtr<Texture> Texture;
		SamplerDesc Sampler;
	};

	struct ModelNode
	{
		std::string Name;
		glm::mat4 ModelMatrix = glm::mat4(1.0f);
		std::vector<ScopePtr<ModelNode>> Children;

		AssetHandle<MeshAsset> Mesh;
	};

	struct ModelAsset
	{
		inline static const AssetType GetType() { return { "Model" }; }
		ScopePtr<ModelNode> RootNode;
	};

	struct MaterialAsset
	{
		inline static const AssetType GetType() { return { "Material" }; }

		float Metallic = 0.5f;
		float Roughness = 0.5f;
		glm::vec4 BaseColor = glm::vec4(1.0f);
		glm::vec4 EmissiveColor = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
		AssetHandle<TextureAsset> ColorTexture;
		AssetHandle<TextureAsset> NormalTexture;
		AssetHandle<TextureAsset> MetallicRoughnessTexture;
		AssetHandle<TextureAsset> EmissionTexture;
		AssetHandle<TextureAsset> AmbientOcclusionTexture;
		float NormalScale = 1.0f;

		std::string Name;
	};
}
