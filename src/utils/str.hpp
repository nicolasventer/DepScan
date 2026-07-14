#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace utils::str
{

	// paired delimiters removed from content (e.g. // ... and /* ... */)
	struct Delimiter
	{
		std::string start;
		std::string end;
	};

	// remove delimited regions; return kept segments in order
	[[nodiscard]] std::vector<std::string_view> stripDelimiters(
		std::string_view content, const std::vector<Delimiter>& delimiterList);

	// trim leading and trailing whitespace
	std::string_view trim(std::string_view str);

	// true when str starts with prefix; optionally return the remainder
	bool bStartWith(std::string_view str, std::string_view prefix, std::string_view* strWithoutPrefix = nullptr);

	// true when str ends with suffix; optionally return the prefix
	bool bEndWith(std::string_view str, std::string_view suffix, std::string_view* strWithoutSuffix = nullptr);

	// strip surrounding single or double quotes
	std::string_view removeQuotes(std::string_view str);

	// copy str with ASCII letters lowercased
	std::string toLower(std::string_view str);

	// split str on delimiter; empty trailing segments are kept
	std::vector<std::string_view> split(std::string_view str, char delimiter);

}; // namespace utils::str
