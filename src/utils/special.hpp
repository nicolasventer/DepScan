#pragma once

#include <string>

namespace utils::special
{
	// true when a path segment needs quoting in D2 output
	bool isSpecialForD2(const std::string& str);
} // namespace utils::special
