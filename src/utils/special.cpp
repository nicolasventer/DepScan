#include "special.hpp"
#include <string>

namespace utils::special
{
	bool isSpecialForD2(const std::string& str)
	{
		// D2-reserved characters and keywords
		return (str.find_first_of(".@$*:") != std::string::npos) || str == "classes" || str == "top";
	}
} // namespace utils::special
