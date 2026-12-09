#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	enum class QueueType
	{
		Direct = 0,
		Copy,
		Compute,
		Num
	};
}
