#pragma once
#include "Level/Entity.hpp"
#include "Core/Common.hpp"

namespace Butterfly
{
	struct NameComponent
	{
		NameComponent(Entity entity)
		{
		}

		std::string Tag;
		std::string Name;
	};
}