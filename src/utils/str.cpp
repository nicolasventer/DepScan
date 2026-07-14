#include "str.hpp"
#include <cctype>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace utils::str
{

	const Delimiter* findDelimiter(std::string_view content, const std::vector<Delimiter>& delimiterList)
	{
		for (const auto& delimiter : delimiterList)
			if (content.starts_with(delimiter.start)) return &delimiter;
		return nullptr;
	}

	std::vector<std::string_view> stripDelimiters(std::string_view content, const std::vector<Delimiter>& delimiterList)
	{
		// walk content left-to-right; drop delimited regions, keep text outside
		std::vector<std::string_view> segments;
		size_t segmentStart = 0;

		for (size_t pos = 0; pos < content.size(); ++pos)
		{
			const Delimiter* matched = findDelimiter(content.substr(pos), delimiterList);
			if (matched == nullptr) continue;

			if (pos > segmentStart) segments.emplace_back(content.substr(segmentStart, pos - segmentStart));

			pos += matched->start.size();
			const auto endPos = content.find(matched->end, pos);
			// unclosed delimiter -- return segments collected so far
			if (endPos == std::string_view::npos) return segments;

			pos = endPos + matched->end.size();
			segmentStart = pos;
		}

		if (segmentStart < content.size()) segments.emplace_back(content.substr(segmentStart));

		return segments;
	}

	std::string_view trim(std::string_view str)
	{
		const auto first = str.find_first_not_of(" \t\r");
		if (first == std::string_view::npos) return {};
		const auto last = str.find_last_not_of(" \t\r");
		return str.substr(first, last - first + 1);
	}

	bool bStartWith(std::string_view str, std::string_view prefix, std::string_view* strWithoutPrefix)
	{
		if (str.size() < prefix.size()) return false;
		const bool result = str.starts_with(prefix);
		if (result && (strWithoutPrefix != nullptr)) *strWithoutPrefix = str.substr(prefix.size());
		return result;
	}

	bool bEndWith(std::string_view str, std::string_view suffix, std::string_view* strWithoutSuffix)
	{
		if (str.size() < suffix.size()) return false;
		const bool result = str.ends_with(suffix);
		if (result && (strWithoutSuffix != nullptr)) *strWithoutSuffix = str.substr(0, str.size() - suffix.size());
		return result;
	}

	std::string_view removeQuotes(std::string_view str)
	{
		if (str.size() < 2) return str;
		const char first = str.front();
		const char last = str.back();
		if ((first == '\'' && last == '\'') || (first == '"' && last == '"')) return str.substr(1, str.size() - 2);
		return str;
	}

	std::string toLower(std::string_view str)
	{
		std::string result(str);
		for (char& c : result) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		return result;
	}

	std::vector<std::string_view> split(std::string_view str, char delimiter)
	{
		std::string_view s = str;
		std::vector<std::string_view> result;
		auto pos = s.find(delimiter);
		while (pos != std::string_view::npos)
		{
			result.emplace_back(s.substr(0, pos));
			s = s.substr(pos + 1);
			pos = s.find(delimiter);
		}
		result.emplace_back(s);
		return result;
	}
}; // namespace utils::str
