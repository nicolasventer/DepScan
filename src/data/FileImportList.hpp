#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct FileImportList
{
	// scanned source file
	std::filesystem::path filePath;
	// imports in source order
	std::vector<std::string> importList;
};
