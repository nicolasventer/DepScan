#pragma once

#include <filesystem>
#include <vector>

struct FileImportPathList
{
	// scanned source file
	std::filesystem::path filePath;
	// imports in source order
	std::vector<std::filesystem::path> importPathList;
};
