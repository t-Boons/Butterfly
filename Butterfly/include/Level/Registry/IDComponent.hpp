#pragma once
#include "Level/Entity.hpp"

namespace Butterfly
{
	class IDComponent
	{
	public:
		IDComponent(Entity entity)
		{
		}

		UUID EntityUUID;
	};
}
