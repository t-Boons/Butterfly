#include "Renderer/GraphicsAPI.hpp"
#include "Renderer/D3D12/D3D12GraphicsAPI.hpp"

namespace Butterfly
{
	GraphicsAPI* Graphics = nullptr;

	void GraphicsAPI::Init(GraphicsAPIType api, bool enableDebug)
	{
		switch (api)
		{
		case GraphicsAPIType::D3D12: Graphics = new D3D12GraphicsAPI(); break;
		default: BF_CORE_LOG_CRITICAL("No valid GraphicsAPI.");
		}
		Graphics->_Init(enableDebug);
	}
}
