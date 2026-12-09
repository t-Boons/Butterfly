#pragma once
#include "D3D12Common.hpp"
#include "D3D12ShaderMacros.hpp"

namespace Butterfly
{
	enum class ShaderType
	{
		Vertex,
		Pixel,
		Compute,
	};

	class Shader : private NonCopyable
	{
	public:
		const ComPtr<IDxcBlob> GetBlob() const { return m_shaderBlob; }

		ShaderType GetType() const { return m_type; }
		uint32_t GetNumBytes() const { return m_numBytes; }
		uint64_t GetHash() const { return m_hash; }

	private:
		Shader(const std::string& filePath, const std::vector<ShaderMacro>& macros, ShaderType type, const std::string& entryPoint);
		static uint64_t CalculateHash(const std::string& filePath, const std::vector<ShaderMacro>& macros);
		static uint64_t CalculateHash(const std::string& filePath, const std::vector<ShaderMacro>& macros, ShaderType type, const std::string& entryPoint);

		friend class CombinedShader;
		friend class ShaderCache;
		friend class PipelineCache;
		const uint64_t m_hash;
		ShaderType m_type;
		ComPtr<IDxcBlob> m_shaderBlob;
		uint32_t m_numBytes;

		inline static std::filesystem::path s_shaderDirectory{};
		inline static std::vector<std::wstring> s_includeDirectories{};
	};

	class CombinedShader : private NonCopyable
	{
	public:
		Shader* GetVertexShader() { return &m_vertexShader; }
		Shader* GetPixelShader() { return &m_pixelShader; }

	private:
		CombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros);

		friend class ShaderCache;
		Shader m_vertexShader;
		Shader m_pixelShader;
	};

	class ShaderCache
	{
	public:
		Shader& GetOrCreate(const std::string& filePath, const std::vector<ShaderMacro>& macros = {});
		CombinedShader& GetOrCreateCombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros = {});

	private:
		std::unordered_map<uint64_t, ScopePtr<Shader>> m_map;
		std::unordered_map<uint64_t, ScopePtr<CombinedShader>> m_combinedShaders;
	};
}
