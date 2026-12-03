#include "Renderer/D3D12/D3D12ShaderCompiler.hpp"
#include "Core/Application.hpp"
#include "Core/GraphicsSystem.hpp"

namespace Butterfly
{
	D3D12ShaderCompiler::D3D12ShaderCompiler()
	{
		ThrowIfFailed(DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&m_utils)));
		ThrowIfFailed(DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&m_shaderCompiler)));
	}

	D3D12ShaderCompiler::~D3D12ShaderCompiler()
	{
		COM_FREE(m_shaderCompiler);
		COM_FREE(m_utils);
	}

	D3D12ShaderCompiler& D3D12ShaderCompiler::Get()
	{
		return Application::Get().GetGraphicsSystem().GetShaderCompiler();
	}
}
