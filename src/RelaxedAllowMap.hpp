#pragma once

#include "GlobMatcher.hpp"
#include <filesystem>
#include <map>
#include <vector>

// allowance rules keyed by source glob, with target globs per source
struct RelaxedAllowMap
{
	// source glob -> allow target globs (trailing ** added when needed)
	std::map<GlobMatcher, std::vector<GlobMatcher>> allowImportListMap;

	// whether the allow map is empty
	[[nodiscard]] bool isEmpty() const;
	// find the allow group for the given file path, or nullptr if not found
	[[nodiscard]] const GlobMatcher* findAllowGroup(const std::filesystem::path& filePath) const;
	// whether importPath is allowed from filePath under configured rules (true if allowed or unspecified)
	[[nodiscard]] bool isImportAllowed(const std::filesystem::path& filePath, const std::filesystem::path& importPath) const;
};
