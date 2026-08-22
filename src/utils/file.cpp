#include "file.hpp"
#include "utils/special.hpp"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>

namespace utils::file
{
	namespace fs = std::filesystem;

	std::string pathToDotted(const fs::path& p)
	{
		std::ostringstream oss;

		for (const auto& segment : p.lexically_normal().relative_path())
		{
			if (segment == ".") continue;
			const auto& segmentStr = segment.string();
			// quote segments that would break D2 syntax
			if (utils::special::isSpecialForD2(segmentStr)) oss << '"' << segmentStr << '"' << ".";
			else oss << segmentStr << ".";
		}

		const std::string result = oss.str();
		// drop trailing dot
		return result.substr(0, result.size() - 1);
	}

	fs::path validPath(const fs::path& p)
	{
		fs::path result;
		for (const auto& segment : p)
		{
			// stop at the first segment containing glob wildcards
			if (segment.string().find_first_of("*?") != std::string::npos) break;
			result /= segment;
		}
		return result;
	}

	fs::path commonPath(const fs::path& a, const fs::path& b)
	{
		fs::path result;
		auto it1 = a.begin();
		auto it2 = b.begin();
		while (it1 != a.end() && it2 != b.end() && *it1 == *it2)
		{
			result /= *it1;
			++it1;
			++it2;
		}
		return result;
	}

	bool tryGetFirstDivergentPaths(const fs::path& pathA, const fs::path& pathB, fs::path& divergentA, fs::path& divergentB)
	{
		// collapse . and .. so sibling imports like "./foo" do not diverge on a "." segment
		const fs::path normalizedA = pathA.lexically_normal();
		const fs::path normalizedB = pathB.lexically_normal();
		fs::path sharedPrefix;
		auto itA = normalizedA.begin();
		auto itB = normalizedB.begin();
		while (itA != normalizedA.end() && itB != normalizedB.end() && *itA == *itB)
		{
			sharedPrefix /= *itA;
			++itA;
			++itB;
		}
		if (itA == normalizedA.end() || itB == normalizedB.end()) return false;
		divergentA = sharedPrefix / *itA;
		divergentB = sharedPrefix / *itB;
		return true;
	}

	bool tryReadFile(const fs::path& path, std::string& content)
	{
		std::ifstream file(path, std::ios::binary);
		if (!file) return false;

		file.seekg(0, std::ios::end);
		const auto size = file.tellg();
		file.seekg(0, std::ios::beg);

		content.resize(static_cast<size_t>(size));
		file.read(content.data(), static_cast<std::streamsize>(size));
		return true;
	}

} // namespace utils::file
