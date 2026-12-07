#include "Renderer/D3D12/D3D12ShaderCompiler.hpp"
#include "Core/Application.hpp"
#include "Core/GraphicsSystem.hpp"

namespace Butterfly
{
	D3D12ShaderCompiler::D3D12ShaderCompiler()
	{
		BF_CORE_LOG_INFO("Initializing D3D12 Shader Compiler");
		ThrowIfFailed(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&m_utils)));
		ThrowIfFailed(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&m_shaderCompiler)));
		BF_CORE_LOG_INFO("D3D12 Shader Compiler initialized");
	}

	D3D12ShaderCompiler::~D3D12ShaderCompiler()
	{
		BF_CORE_LOG_INFO("Destroying D3D12 Shader Compiler");
		COM_FREE(m_shaderCompiler);
		COM_FREE(m_utils);
	}

	D3D12ShaderCompiler& D3D12ShaderCompiler::Get()
	{
		return Application::Get().GetGraphicsSystem().GetShaderCompiler();
	}
}
