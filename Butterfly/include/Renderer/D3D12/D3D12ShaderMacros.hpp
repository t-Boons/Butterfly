#pragma once
#include "Core/Common.hpp"

namespace Butterfly
{
    struct ShaderMacro
	{
		ShaderMacro(const std::string& name, const std::string& value)
			: Name(name), Value(value)
		{}

		ShaderMacro(const std::string& name)
			: Name(name), Value("1")
		{}

		ShaderMacro()
			: Name(""), Value("1")
		{}

		std::string Name;
		std::string Value;
	};
}