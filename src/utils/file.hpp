#pragma once

#include <filesystem>
#include <string>

namespace utils::file
{
	// convert a path to dotted notation for D2 output (quote special segments)
	std::string pathToDotted(const std::filesystem::path& p);

	// strip trailing glob wildcards (* ?) from a path
	std::filesystem::path validPath(const std::filesystem::path& p);

	// longest shared prefix of two paths
	std::filesystem::path commonPath(const std::filesystem::path& a, const std::filesystem::path& b);

	// write each path through the first segment where they differ; false when one path prefixes the other
	// paths are lexically normalized first so "./foo" does not diverge on a "." segment
	// e.g. /a/b/c/d and /a/b/e/f -> /a/b/c and /a/b/e, return true
	// e.g. /a/b/c and /a/b/c/d -> false (one path is a prefix of the other)
	bool tryGetFirstDivergentPaths(const std::filesystem::path& pathA,
		const std::filesystem::path& pathB,
		std::filesystem::path& divergentA,
		std::filesystem::path& divergentB);

	// read entire file into content; return false on failure
	bool tryReadFile(const std::filesystem::path& path, std::string& content);

} // namespace utils::file
