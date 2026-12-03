#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
	enum class ColorSpace : uint32_t
	{
		SRGB,
		GammaApprox,
		Linear
	};

	enum class QueueType
	{
		Direct = 0,
		Copy,
		Compute,
		Num
	};
}