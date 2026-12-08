#pragma once
#include "D3D12Common.hpp"
#include "D3D12Types.hpp"

namespace Butterfly
{
	class D3D12ShaderCompiler
	{
	public:
		D3D12ShaderCompiler();
		~D3D12ShaderCompiler();

		static IDxcCompiler3& GetShaderCompiler() { return *Get().m_shaderCompiler; }
		static IDxcUtils& GetUtils() { return *Get().m_utils; }

		
	private:
		static D3D12ShaderCompiler& Get();

		IDxcCompiler3* m_shaderCompiler;
		IDxcUtils* m_utils;
	};
}
