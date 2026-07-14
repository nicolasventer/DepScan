#include "RelaxedAllowMap.hpp"
#include "GlobMatcher.hpp"
#include <filesystem>
#include <map>
#include <vector>

bool RelaxedAllowMap::isEmpty() const { return allowImportListMap.empty(); }

const GlobMatcher* RelaxedAllowMap::findAllowGroup(const std::filesystem::path& filePath) const
{
	if (allowImportListMap.empty()) return nullptr;
	for (const auto& [from, _] : allowImportListMap)
		if (from.match(filePath)) return &from;
	return nullptr;
}

bool RelaxedAllowMap::isImportAllowed(const std::filesystem::path& filePath, const std::filesystem::path& importPath) const
{
	if (allowImportListMap.empty()) return true; // all imports allowed when no rules configured
	for (const auto& [from, allowIncludeList] : allowImportListMap)
	{
		if (!from.match(filePath)) continue; // source matched -- check each allowed target glob
		for (const auto& allowInclude : allowIncludeList)
			if (allowInclude.match(importPath)) return true; // import allowed
		return false;										 // import not allowed
	}
	return true; // source file matches no rule set -- import allowed
}
