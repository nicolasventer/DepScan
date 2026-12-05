#include "Output.hpp"
#include "FileImportPathList.hpp"
#include "GlobMatcher.hpp"
#include "PathStripper.hpp"
#include "RelaxedAllowMap.hpp"
#include "assert/assert.h"
#include <cstddef>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace detail
{
	static std::vector<std::filesystem::path> globMatcherToPathList(const std::vector<GlobMatcher>& globMatcherList)
	{
		std::vector<std::filesystem::path> pathList;
		pathList.reserve(globMatcherList.size());
		for (const auto& globMatcher : globMatcherList) pathList.push_back(globMatcher.getAbsolutePattern());
		return pathList;
	}
} // namespace detail

void Output::setBaseAttributes(size_t argc,
	char* const argv[],
	const std::filesystem::path& basePathToSet,
	const std::string& detectedLanguageToSet,
	const std::string& algoD2ToSet,
	const std::string& commentToSet)
{
	commandLine.assign(argv, argv + argc);
	basePath = basePathToSet;
	detectedLanguage = detectedLanguageToSet;
	algoD2 = algoD2ToSet;
	comment = commentToSet;
}

void Output::setResolvedFileList(const std::vector<std::filesystem::path>& fileToScanList,
	const RelaxedAllowMap& relaxedAllowMap,
	const std::map<std::filesystem::path, std::filesystem::path>& referencePathMap)
{
	std::set<std::filesystem::path> groupPathSet;
	if (relaxedAllowMap.isEmpty())
	{
		for (const auto& filePath : fileToScanList)
		{
			ASSERT(referencePathMap.contains(filePath), "File not found in reference path map: %s", filePath.string().c_str());
			const auto& groupPath = referencePathMap.at(filePath);
			if (groupPathSet.insert(groupPath).second) groupPathList.push_back(groupPath);
		}
	}
	else
	{
		for (const auto& filePath : fileToScanList)
		{
			const auto* allowGroup = relaxedAllowMap.findAllowGroup(filePath);
			if (allowGroup == nullptr)
			{
				unspecifiedFileList.push_back(filePath);
			}
			else
			{
				ASSERT(
					referencePathMap.contains(filePath), "File not found in reference path map: %s", filePath.string().c_str());
				const auto& groupPath = referencePathMap.at(filePath);
				if (groupPathSet.insert(groupPath).second) groupPathList.push_back(groupPath);
			}
		}
	}
}

void Output::setForbiddenImports(
	const std::vector<FileImportPathList>& forbiddenImportListList, const RelaxedAllowMap& relaxedAllowMap)
{
	this->forbiddenImportPathListList = forbiddenImportListList;
	for (const auto& forbiddenImportPathList : forbiddenImportListList)
	{
		const auto* allowGroup = relaxedAllowMap.findAllowGroup(forbiddenImportPathList.filePath);
		ASSERT(allowGroup != nullptr,
			"Allow group not found for forbidden import: %s",
			forbiddenImportPathList.filePath.string().c_str());
		const auto& allowImportPathList = relaxedAllowMap.allowImportListMap.at(*allowGroup);
		forbiddenToAllowImportGroupMap[forbiddenImportPathList.filePath].allowGroup = allowGroup->getAbsolutePattern();
		forbiddenToAllowImportGroupMap[forbiddenImportPathList.filePath].allowedImportPathList
			= detail::globMatcherToPathList(allowImportPathList);
	}
}

void Output::setAllowedImports(const std::vector<FileImportPathList>& referenceAllowedImportList)
{
	this->referenceAllowedImportPathListList.reserve(referenceAllowedImportList.size());
	for (const auto& referenceAllowedImport : referenceAllowedImportList)
		if (!referenceAllowedImport.importPathList.empty())
			this->referenceAllowedImportPathListList.push_back(referenceAllowedImport);
}

void Output::setUnresolvedImportsAndFiles(const std::vector<FileImportPathList>& unresolvedImportListList)
{
	this->unresolvedImportPathListList = unresolvedImportListList;
	for (const auto& unresolvedImportPathList : unresolvedImportListList)
		for (const auto& importPath : unresolvedImportPathList.importPathList) unresolvedFileList.push_back(importPath);
}

void Output::stripAllPath()
{
	PathStripper pathStripper(basePath);
	for (auto& filePath : groupPathList) filePath = pathStripper.strip(filePath);
	for (auto& filePath : unspecifiedFileList) filePath = pathStripper.strip(filePath);
	for (auto& filePath : unresolvedFileList) filePath = pathStripper.strip(filePath);
	for (auto& forbiddenImportPathList : forbiddenImportPathListList)
	{
		forbiddenImportPathList.filePath = pathStripper.strip(forbiddenImportPathList.filePath);
		for (auto& importPath : forbiddenImportPathList.importPathList) importPath = pathStripper.strip(importPath);
	}
	for (auto& referenceAllowedImportPathList : referenceAllowedImportPathListList)
	{
		referenceAllowedImportPathList.filePath = pathStripper.strip(referenceAllowedImportPathList.filePath);
		for (auto& importPath : referenceAllowedImportPathList.importPathList) importPath = pathStripper.strip(importPath);
	}
	for (auto& unresolvedImportPathList : unresolvedImportPathListList)
	{
		unresolvedImportPathList.filePath = pathStripper.strip(unresolvedImportPathList.filePath);
		for (auto& importPath : unresolvedImportPathList.importPathList) importPath = pathStripper.strip(importPath);
	}
}