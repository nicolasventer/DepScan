#pragma once

#include "data/Output.hpp"
#include <string>

namespace utils::d2
{
	[[nodiscard]] std::string render(const Output& output, const std::string& templateContent);

} // namespace utils::d2
