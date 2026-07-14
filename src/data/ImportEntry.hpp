#pragma once

#include <filesystem>

struct ImportEntry
{
	// file that performs the import
	std::filesystem::path filePath;
	// resolved or attempted import target
	std::filesystem::path importPath;
};

// lexicographic order on (filePath, importPath); used by std::set to deduplicate import pairs
[[nodiscard]] inline bool operator<(const ImportEntry& lhs, const ImportEntry& rhs) noexcept
{
	if (lhs.filePath != rhs.filePath) return lhs.filePath < rhs.filePath;
	return lhs.importPath < rhs.importPath;
}