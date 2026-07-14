#pragma once

#include <vector>

#include "FileImportPathList.hpp"

// imports grouped by resolution and allowance status
struct ImportListByStatus
{
	std::vector<FileImportPathList> allowedImportList; // should be renamed allowedImportPathListList
	std::vector<FileImportPathList> forbiddenImportList;
	// imports that failed to resolve
	std::vector<FileImportPathList> unresolvedImportList;
};
