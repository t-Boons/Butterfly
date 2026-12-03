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

		IDxcCompiler3& GetShaderCompiler() const { return *m_shaderCompiler; }
		IDxcUtils& GetUtils() const { return *m_utils; }

		static D3D12ShaderCompiler& Get();

	private:
		IDxcCompiler3* m_shaderCompiler;
		IDxcUtils* m_utils;
	};
}
