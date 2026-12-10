#include "Renderer/D3D12/D3D12Shader.hpp"
#include "Renderer/D3D12/D3D12ShaderCompiler.hpp"
#include "Core/FileSystem.hpp"

namespace Butterfly
{
	namespace Utils
	{
		inline const wchar_t* ShaderTypeToTargetProfile(ShaderType type)
		{
			BF_PROFILE_EVENT();

			switch (type)
			{
			case ShaderType::Pixel: return L"ps_6_6";
			case ShaderType::Vertex: return L"vs_6_6";
			case ShaderType::Compute: return L"cs_6_6";
			}

			BF_CORE_LOG_CRITICAL("Invalid ShaderType given.");
			return nullptr;
		}

		inline ShaderType ShaderTypeFromFilePath(const std::string& filePath)
		{
			BF_PROFILE_EVENT();
			if (filePath.ends_with("_vs.hlsl"))
				return ShaderType::Vertex;
			else if (filePath.ends_with("_ps.hlsl"))
				return ShaderType::Pixel;
			else if (filePath.ends_with("_cs.hlsl"))
				return ShaderType::Compute;
			BF_CORE_LOG_CRITICAL("Invalid shader file path: %s", filePath.c_str());
			return ShaderType::Vertex;
		}
	}

	uint64_t Shader::CalculateHash(const std::string& filePath, const std::vector<ShaderMacro>& macros)
	{
		const std::hash<std::string> hashString;
		uint64_t hash = hashString(filePath);
		for (const auto& macro : macros)
		{
			Utils::SumHash(hash, hashString(macro.Name));
			Utils::SumHash(hash, hashString(macro.Value));
		}
		return hash;
	}

	uint64_t Shader::CalculateHash(const std::string& filePath, const std::vector<ShaderMacro>& macros, ShaderType type, const std::string& entryPoint)
	{
		uint64_t hash = CalculateHash(filePath, macros);
		Utils::SumHash(hash, static_cast<uint32_t>(type));
		Utils::SumHash(hash, std::hash<std::string>()(entryPoint));
		return hash;
	}

	Shader::Shader(const std::string& filePath, const std::vector<ShaderMacro>& macros, ShaderType type, const std::string& entryPoint)
		: m_hash(CalculateHash(filePath, macros, type, entryPoint)), m_type(type)
	{
		BF_PROFILE_EVENT();

		const std::wstring wideEntryPoint = Utils::StringToWString(entryPoint);
		ComPtr<IDxcResult> result;
		bool success = false;
		while (!success)
		{
			// Only run this initialization once to set up the shader directory and include directories.
			if(s_shaderDirectory.empty())
			{
				s_shaderDirectory = FileSystem::GetShaderDirectory();
				const std::wstring prefix = L"-I";
				s_includeDirectories.push_back(prefix + s_shaderDirectory.wstring());
			}
			const std::filesystem::path shaderFilePath = s_shaderDirectory / std::filesystem::path(filePath).filename();

			uint32_t codePage = CP_UTF8;
			ComPtr<IDxcBlobEncoding> sourceBlob;
			ThrowIfFailed(D3D12ShaderCompiler::GetUtils().LoadFile(shaderFilePath.wstring().c_str(), &codePage, &sourceBlob));

			ComPtr<IDxcCompilerArgs> args;

#ifdef BUTTERFLY_DEBUG
			std::vector<LPCWSTR> includeArgs
			{
				L"-all_resources_bound",
				L"-Zi",
				L"-Qembed_debug",
			};
#else
			std::vector<LPCWSTR> includeArgs
			{
				L"-all_resources_bound"
			};
#endif
			for (const auto& dir : s_includeDirectories)
			{
				includeArgs.push_back(dir.c_str());
			}

			std::vector<DxcDefine> defines(macros.size());
			std::vector<std::wstring> macroNames(macros.size());
			std::vector<std::wstring> macroValues(macros.size());
			for (uint32_t i = 0; i < macros.size(); ++i)
			{
				macroNames[i] = Utils::StringToWString(macros[i].Name);
				macroValues[i] = Utils::StringToWString(macros[i].Value);
			}

			for (uint32_t i = 0; i < macros.size(); ++i)
			{
				DxcDefine define;
				define.Name = macroNames[i].c_str();
				define.Value = macroValues[i].c_str();
				defines[i] = define;
			}
				
			ThrowIfFailed(D3D12ShaderCompiler::GetUtils().BuildArguments(
				shaderFilePath.wstring().c_str(),
				wideEntryPoint.c_str(),
				Utils::ShaderTypeToTargetProfile(m_type),
				includeArgs.data(),
				includeArgs.size(),
				defines.data(),
				defines.size(),
				&args));

			const DxcBuffer shaderBuffer = DxcBuffer{ sourceBlob->GetBufferPointer(), sourceBlob->GetBufferSize(), DXC_CP_ACP };

			ComPtr<IDxcIncludeHandler> includeHandler;
			ThrowIfFailed(D3D12ShaderCompiler::GetUtils().CreateDefaultIncludeHandler(&includeHandler));

			ThrowIfFailed(D3D12ShaderCompiler::GetShaderCompiler().Compile(&shaderBuffer, args->GetArguments(), args->GetCount(), includeHandler.Get(), IID_PPV_ARGS(&result)));

			ComPtr<IDxcBlobUtf8> errors;
			ThrowIfFailed(result->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&errors), nullptr));
			if (errors && errors->GetStringLength() > 0)
			{
				std::stringstream ss;
				ss << "Shader compilation errors:\n" << errors->GetStringPointer();
				BF_CORE_LOG_ERROR("%s", ss.str().c_str());
				MessageBoxA(GetActiveWindow(), "Retry shader compilation?", "Shader compilation failed.", MB_OK);
				continue;
			}

			success = true;
		}

		ThrowIfFailed(result->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&m_shaderBlob), nullptr));

		m_numBytes = static_cast<uint32_t>(m_shaderBlob->GetBufferSize());
	}


	CombinedShader::CombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros)
		: m_vertexShader(filePath, macros, ShaderType::Vertex, "VSMain"),
		  m_pixelShader(filePath, macros, ShaderType::Pixel, "PSMain")
	{
	}

	Shader& ShaderCache::GetOrCreate(const std::string& filePath, const std::vector<ShaderMacro>& macros)
	{
		BF_PROFILE_EVENT();

		const uint64_t hash = Shader::CalculateHash(filePath, macros);
		auto shader = m_map.find(hash);
		if (shader == m_map.end())
		{
			
			ShaderType type = Utils::ShaderTypeFromFilePath(filePath);
			std::string entryPoint = "VSMain";
			if(type == ShaderType::Pixel)
				entryPoint = "PSMain";
				if(type == ShaderType::Compute)
				entryPoint = "CSMain";
				
				BF_CORE_LOG_TRACE("Compiling Shader with filePath: %s", filePath.c_str());
				ScopePtr<Shader> compiledShader(new Shader(filePath, macros, type, entryPoint));
				BF_CORE_LOG_TRACE("Created New Shader with filePath: %s", filePath.c_str());
			shader = m_map.emplace(hash, std::move(compiledShader)).first;
		}

		return *shader->second;
	}

	CombinedShader& ShaderCache::GetOrCreateCombinedShader(const std::string& filePath, const std::vector<ShaderMacro>& macros)
	{
		BF_PROFILE_EVENT();

		const uint64_t hash = Shader::CalculateHash(filePath, macros);
		auto shader = m_combinedShaders.find(hash);
		if (shader == m_combinedShaders.end())
		{
			BF_CORE_LOG_TRACE("Compiling Combined Shader with filePath: %s", filePath.c_str());
			ScopePtr<CombinedShader> compiledShader(new CombinedShader(filePath, macros));
			BF_CORE_LOG_TRACE("Created New Combined Shader with filePath: %s", filePath.c_str());
			shader = m_combinedShaders.emplace(hash, std::move(compiledShader)).first;
		}

		return *shader->second;
	}
}
