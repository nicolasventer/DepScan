#pragma once

#include "jwrap/jwrap.hpp"
#include <filesystem>
#include <vector>

struct FileImportPathList
{
	// scanned source file
	std::filesystem::path filePath;
	// imports in source order
	std::vector<std::filesystem::path> importPathList;
};
JW_JSON_OBJECT(FileImportPathList, filePath, importPathList)
