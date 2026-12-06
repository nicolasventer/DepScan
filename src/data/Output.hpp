#pragma once

#include "FileImportPathList.hpp"
#include "jwrap/jwrap.hpp"
#include "RelaxedAllowMap.hpp"
#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

struct AllowImportGroup
{
	std::filesystem::path allowGroup;
	// allowed imports for the allow group
	std::vector<std::filesystem::path> allowedImportPathList;
};
JW_JSON_OBJECT(AllowImportGroup, allowGroup, allowedImportPathList)

// output data
struct Output
{
	// === BASE ATTRIBUTES ===

	// original argv, for reproducing or tweaking the command
	std::vector<std::string> commandLine;
	// path prefix stripped from output paths
	std::filesystem::path basePath;
	// language detected with "auto" or explicit alias
	std::string detectedLanguage;
	// D2 layout algorithm: dagre, elk, or tala
	std::string algoD2;
	// note supplied by the language; empty when it has nothing to add
	std::string comment;

	// === FILE LIST ===

	// group paths for specified files
	std::vector<std::filesystem::path> groupPathList;
	// files that are not specified in the config
	std::vector<std::filesystem::path> unspecifiedFileList;
	// files that are created from unresolved imports
	std::vector<std::filesystem::path> unresolvedFileList;

	// === IMPORT LIST ===

	// allowed imports remapped with reference paths
	std::vector<FileImportPathList> referenceAllowedImportPathListList;
	// forbidden imports
	std::vector<FileImportPathList> forbiddenImportPathListList;
	// forbidden imports mapped to their allow groups
	std::map<std::filesystem::path, AllowImportGroup> forbiddenToAllowImportGroupMap;
	// unresolved imports
	std::vector<FileImportPathList> unresolvedImportPathListList;

	void setBaseAttributes(size_t argc,
		char* const argv[],
		const std::filesystem::path& basePathToSet,
		const std::string& detectedLanguageToSet,
		const std::string& algoD2ToSet,
		const std::string& commentToSet);

	void setResolvedFileList(const std::vector<std::filesystem::path>& fileToScanList,
		const RelaxedAllowMap& relaxedAllowMap,
		const std::map<std::filesystem::path, std::filesystem::path>& referencePathMap);

	void setAllowedImports(const std::vector<FileImportPathList>& referenceAllowedImportList);

	void setForbiddenImports(
		const std::vector<FileImportPathList>& forbiddenImportListList, const RelaxedAllowMap& relaxedAllowMap);

	void setUnresolvedImportsAndFiles(const std::vector<FileImportPathList>& unresolvedImportListList);

	void stripAllPath();
};
JW_JSON_OBJECT(Output,
	commandLine,
	basePath,
	detectedLanguage,
	algoD2,
	comment,
	groupPathList,
	unspecifiedFileList,
	unresolvedFileList,
	referenceAllowedImportPathListList,
	forbiddenImportPathListList,
	forbiddenToAllowImportGroupMap,
	unresolvedImportPathListList)
