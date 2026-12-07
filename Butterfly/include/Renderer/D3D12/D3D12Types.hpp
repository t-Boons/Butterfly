#pragma once
#include "D3D12Common.hpp"
#include "Renderer/Types.hpp"

namespace Butterfly
{
	inline D3D12_COMMAND_LIST_TYPE DXQueueTypeFromQueueType(QueueType type)
	{
		switch (type)
		{
		case QueueType::Direct: return D3D12_COMMAND_LIST_TYPE_DIRECT;
		case QueueType::Copy: return D3D12_COMMAND_LIST_TYPE_COPY;
		case QueueType::Compute: return D3D12_COMMAND_LIST_TYPE_COMPUTE;
		default: BF_CORE_ASSERT(false, "Invalid QueueType"); return static_cast<D3D12_COMMAND_LIST_TYPE>(-1);
		}
	}

	inline QueueType QueueTypeFromDXQueueType(D3D12_COMMAND_LIST_TYPE type)
	{
		switch (type)
		{
		case D3D12_COMMAND_LIST_TYPE_DIRECT: return QueueType::Direct;
		case D3D12_COMMAND_LIST_TYPE_COPY: return QueueType::Copy;
		case D3D12_COMMAND_LIST_TYPE_COMPUTE: return QueueType::Compute;
		default: BF_CORE_ASSERT(false, "Invalid D3D12_COMMAND_LIST_TYPE"); return static_cast<QueueType>(-1);
		}
	}
}
