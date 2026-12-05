#include "mainPipeline.hpp"
#include "Config.hpp"
#include "RelaxedAllowMap.hpp"
#include "Verbose.hpp"
#include "data/FileImportList.hpp"
#include "data/FileImportPathList.hpp"
#include "data/ImportEntry.hpp"
#include "data/ImportListByStatus.hpp"
#include "data/ImportStatus.hpp"
#include "languages/interfaces/ILanguage.hpp"
#include "utils/d2.hpp"
#include "utils/file.hpp"
#include "utils/json.hpp" // IWYU pragma: keep
#include "utils/str.hpp"
#include <assert/assert.h>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <logger/logger.h>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include <yyjsonWrap/yyjsonWrap.hpp>

namespace fs = std::filesystem;

namespace detail
{
	static void appendImportPath(std::vector<FileImportPathList>& importList, const ImportEntry& importEntry)
	{
		if (importList.empty() || importList.back().filePath != importEntry.filePath)
			importList.push_back({.filePath = importEntry.filePath, .importPathList = {}});
		importList.back().importPathList.emplace_back(importEntry.importPath);
	}

	static std::vector<fs::path>& ensureImportPathListIndexed(
		std::vector<FileImportPathList>& importList, std::map<fs::path, size_t>& filePathToIndexMap, const fs::path& filePath)
	{
		if (!filePathToIndexMap.contains(filePath))
		{
			filePathToIndexMap[filePath] = importList.size();
			importList.push_back({.filePath = filePath, .importPathList = {}});
		}
		return importList[filePathToIndexMap.at(filePath)].importPathList;
	}
} // namespace detail

void logConfig(const Config& cfg)
{
	MutDocWrapper doc;
	MutValueWrapper root = doc;
	root = cfg;
	LOG_DEBUG("Config:", root.toString(EPrettyPrint::Pretty));
}

[[nodiscard]] std::filesystem::path computeRootPath(const Config& cfg)
{
	ASSERT(!cfg.scanGlobList.empty(), "No scan globs provided");
	auto rootScanPath = utils::file::validPath(std::filesystem::absolute(cfg.scanGlobList.front()));
	for (const auto& scanGlob : cfg.scanGlobList)
	{
		auto path = std::filesystem::absolute(scanGlob);
		rootScanPath = utils::file::commonPath(path, rootScanPath);
	}
	LOG_INFO("Root scan path:", rootScanPath);
	return rootScanPath;
}

[[nodiscard]] std::filesystem::path computeBasePath(const Config& cfg, const std::filesystem::path& rootScanPath)
{
	for (const auto& scanGlob : cfg.scanGlobList)
	{
		if (fs::path(scanGlob).is_absolute())
		{
			const auto basePath = rootScanPath.parent_path();
			LOG_INFO("Base path:", basePath);
			return basePath;
		}
	}
	const auto basePath = fs::current_path();
	LOG_INFO("Base path:", basePath);
	return basePath;
}

std::vector<fs::path> getFileToScanList(
	const Config& cfg, const fs::path& rootScanPath, const languages::interfaces::ILanguage& language)
{
	std::vector<fs::path> fileToScanList;
	Verbose::get().step("Collecting files");
	for (const auto& entry : fs::recursive_directory_iterator(rootScanPath))
	{
		if (!entry.is_regular_file()) continue;
		if (!language.isLanguageFile(entry.path())) continue;
		if (!cfg.bFileShouldBeScanned(entry.path())) continue;
		fileToScanList.push_back(entry.path());
		LOG_DEBUG("Adding file to scan:", entry.path().string());
	}
	LOG_INFO("File to scan count:", fileToScanList.size());
	return fileToScanList;
}

std::vector<FileImportList> getFileImportListList(
	const std::vector<fs::path>& fileToScanList, const languages::interfaces::ILanguage& language)
{
	std::vector<FileImportList> fileImportListList;
	fileImportListList.reserve(fileToScanList.size());
	Verbose::Tracker tracker("Extracting imports", fileToScanList.size(), "files");
	for (const auto& filePath : fileToScanList)
	{
		auto importList = language.getImportList(filePath);
#if LOG_LEVEL <= DEBUG
		LOG_DEBUG("Extracted imports:", filePath.string(), "(", importList.size(), ")");
		for (const auto& import : importList) LOG_DEBUG("  ", import);
#endif
		fileImportListList.push_back({.filePath = filePath, .importList = std::move(importList)});
		tracker.tick();
	}
	return fileImportListList;
}

std::vector<ImportStatus> getImportStatusList(
	const Config& cfg, const std::vector<FileImportList>& fileImportListList, const languages::interfaces::ILanguage& language)
{
	std::vector<ImportStatus> importStatusList;
	size_t totalImportCount = 0;
	for (const auto& fileImportList : fileImportListList) totalImportCount += fileImportList.importList.size();
	Verbose::Tracker tracker("Resolving imports", totalImportCount, "imports");
	for (const auto& [filePath, importList] : fileImportListList)
	{
		auto fileParentPath = filePath.parent_path();
		for (const auto& import : importList)
		{
			tracker.tick();
			fs::path resolvedPath;
			// resolve relative to the importing file directory
			if (language.resolveImport(fileParentPath, import, resolvedPath))
			{
				importStatusList.push_back({.filePath = filePath, .resolution = ResolvedImport{.resolvedPath = resolvedPath}});
				continue;
			}

			std::string resolvedImport;
			// try standard-library resolution
			if (language.resolveStdImport(import, resolvedImport))
			{
				importStatusList.push_back(
					{.filePath = filePath, .resolution = StandardImport{.resolvedStdImport = resolvedImport}});
				continue;
			}

			// try per-file include paths first, then each -i resolution include path
			bool bResolved = false;
			const auto additionalResolutionIncludePathList = language.getAdditionalResolutionIncludePathList(filePath);
			for (const auto& resolutionIncludePathList : {additionalResolutionIncludePathList, cfg.resolutionIncludePathList})
			{
				for (const auto& resolutionIncludePath : resolutionIncludePathList)
				{
					if (language.resolveImport(resolutionIncludePath, import, resolvedPath))
					{
						importStatusList.push_back(
							{.filePath = filePath, .resolution = ResolvedImport{.resolvedPath = resolvedPath}});
						bResolved = true;
						break;
					}
				}
				if (bResolved) continue;
			}

			// record as unresolved with a best-guess path
			importStatusList.push_back({.filePath = filePath,
				.resolution = UnresolvedImport{.unresolvedPath = (fileParentPath / import).lexically_normal()}});
		}
	}
	return importStatusList;
}

ImportListByStatus getImportListByStatus(
	const Config& cfg, const std::vector<ImportStatus>& importStatusList, const RelaxedAllowMap& relaxedAllowMap)
{
	ImportListByStatus importListByStatus;
	Verbose::Tracker tracker("Classifying imports", importStatusList.size(), "imports");
	for (const auto& importStatus : importStatusList)
	{
		tracker.tick();
		if (const auto& standardImport = std::get_if<StandardImport>(&importStatus.resolution))
		{
			// optional: keep standard-library imports in allowed output
			if (cfg.bKeepStdInOutput)
				detail::appendImportPath(importListByStatus.allowedImportList,
					{.filePath = importStatus.filePath, .importPath = standardImport->resolvedStdImport});
		}
		else if (const auto& resolvedImport = std::get_if<ResolvedImport>(&importStatus.resolution))
		{
			if (cfg.isFileExcluded(resolvedImport->resolvedPath)) continue;
			// bucket by relaxed allowance rules
			bool bAllowed = relaxedAllowMap.isImportAllowed(importStatus.filePath, resolvedImport->resolvedPath);
			LOG_DEBUG("Import", importStatus.filePath.string());
			LOG_DEBUG("  ->", resolvedImport->resolvedPath.string(), "==>", bAllowed ? "Allowed" : "Forbidden");
			auto& importList = bAllowed ? importListByStatus.allowedImportList : importListByStatus.forbiddenImportList;
			detail::appendImportPath(importList, {.filePath = importStatus.filePath, .importPath = resolvedImport->resolvedPath});
		}
		else if (const auto& unresolvedImport = std::get_if<UnresolvedImport>(&importStatus.resolution))
		{
			if (cfg.bExcludeUnresolved || cfg.isFileExcluded(unresolvedImport->unresolvedPath)) continue;
			// unresolved imports always go to the unresolved list
			LOG_DEBUG("Import", importStatus.filePath.string());
			LOG_DEBUG("  ->", unresolvedImport->unresolvedPath.string(), "==>", "Unresolved");
			detail::appendImportPath(importListByStatus.unresolvedImportList,
				{.filePath = importStatus.filePath, .importPath = unresolvedImport->unresolvedPath});
		}
		else
		{
			LOG_ERROR("Unknown import status type:", typeid(importStatus.resolution).name());
		}
	}
	return importListByStatus;
}

std::map<fs::path, fs::path> getGroupPathMap(const Config& cfg,
	const std::vector<fs::path>& fileToScanList,
	const std::vector<FileImportPathList>& allowedImportPathListList)
{
	std::map<fs::path, fs::path> groupPathMap;
	for (const auto& fileToScan : fileToScanList) groupPathMap[fileToScan] = cfg.getGroupPath(fileToScan);
	for (const auto& allowedImportPathList : allowedImportPathListList)
	{
		groupPathMap[allowedImportPathList.filePath] = cfg.getGroupPath(allowedImportPathList.filePath);
		for (const auto& importPath : allowedImportPathList.importPathList)
			groupPathMap[importPath] = cfg.getGroupPath(importPath);
	}
	return groupPathMap;
}

std::map<fs::path, std::vector<fs::path>> getAllowedImportListMap(
	const std::vector<FileImportPathList>& allowedImportPathListList)
{
	std::map<fs::path, std::vector<fs::path>> allowedImportListMap;
	for (const auto& allowedImportPathList : allowedImportPathListList)
		allowedImportListMap[allowedImportPathList.filePath] = allowedImportPathList.importPathList;
	return allowedImportListMap;
}

std::map<fs::path, fs::path> getReferencePathMap(const std::map<fs::path, fs::path>& groupPathMap,
	const std::map<fs::path, std::vector<fs::path>>& allowedImportListMap,
	const languages::interfaces::ILanguage& language)
{
	std::map<fs::path, fs::path> referencePathMap;
	// map each file to its language-specific reference path (e.g. pair .cpp with same-stem header)
	for (const auto& [filePath, _] : groupPathMap)
		referencePathMap[filePath] = language.getReferencePath(filePath, allowedImportListMap);
	return referencePathMap;
}

std::vector<FileImportPathList> getReferenceAllowedImportPathListList(const Config& cfg,
	const std::vector<FileImportPathList>& allowedImportPathListList,
	const std::map<fs::path, fs::path>& referencePathMap)
{
	std::vector<FileImportPathList> referenceAllowedImportList;
	std::set<ImportEntry> referenceAllowedImportSet;
	std::map<fs::path, size_t> referenceFilePathToIndexMap;
	for (const auto& allowedImportPathList : allowedImportPathListList)
	{
		ASSERT(referencePathMap.contains(allowedImportPathList.filePath),
			"File not found in reference path map: %s",
			allowedImportPathList.filePath.string().c_str());
		const auto& referenceFilePath = referencePathMap.at(allowedImportPathList.filePath);
		for (const auto& importPath : allowedImportPathList.importPathList)
		{
			const auto& referenceImportFilePath = referencePathMap.at(importPath);
			ImportEntry referenceAllowedImportEntry;
			detail::ensureImportPathListIndexed(referenceAllowedImportList, referenceFilePathToIndexMap, referenceFilePath);
			detail::ensureImportPathListIndexed(referenceAllowedImportList, referenceFilePathToIndexMap, referenceImportFilePath);
			if (cfg.bBrotherLinks)
			{
				// link at the first path segment where importer and import diverge
				fs::path divergentA;
				fs::path divergentB;
				if (!utils::file::tryGetFirstDivergentPaths(referenceFilePath, referenceImportFilePath, divergentA, divergentB))
					continue;
				if (divergentA == divergentB) continue;
				referenceAllowedImportEntry = {.filePath = divergentA, .importPath = divergentB};
			}
			else
			{
				// skip self-imports after reference remapping
				if (referenceImportFilePath == referenceFilePath) continue;
				referenceAllowedImportEntry = {.filePath = referenceFilePath, .importPath = referenceImportFilePath};
			}
			if (!referenceAllowedImportSet.insert(referenceAllowedImportEntry).second) continue;
			detail::ensureImportPathListIndexed(
				referenceAllowedImportList, referenceFilePathToIndexMap, referenceAllowedImportEntry.filePath)
				.push_back(referenceAllowedImportEntry.importPath);
			LOG_DEBUG("Adding allowed import:",
				referenceAllowedImportEntry.filePath.string(),
				"->",
				referenceAllowedImportEntry.importPath.string());
		}
	}
	LOG_INFO("Reference allowed import count:", referenceAllowedImportList.size());
	return referenceAllowedImportList;
}

std::string outputToJsonString(const Output& output)
{
	MutDocWrapper doc;
	MutValueWrapper root = doc;
	root = output;
	return root.toString(EPrettyPrint::Pretty);
}

std::string outputToD2String(const Output& output, const std::string& d2Template)
{
	return utils::d2::render(output, d2Template);
}

void writeOutput(const Config& cfg, const std::string& jsonString, const std::string& d2String)
{
	Verbose::get().step("Writing output");
	if (cfg.outputPathList.empty()) std::cout << "\n" << (cfg.bUseJsonForStdOutput ? jsonString : d2String);
	else
	{
		for (const auto& outputPath : cfg.outputPathList)
		{
			if (outputPath.has_parent_path()) std::filesystem::create_directories(outputPath.parent_path());
			std::ofstream ofs(outputPath);
			if (!ofs.is_open())
			{
				std::cerr << "Failed to open output file: " << outputPath.string() << "\n";
				continue;
			}
			ofs << (utils::str::bEndWith(outputPath.string(), ".json") ? jsonString : d2String);
			std::cout << "Generated: " << outputPath << "\n";
		}
	}
}

void logImportStats(const std::vector<FileImportList>& fileImportListList, const std::vector<ImportStatus>& importStatusList)
{
#if LOG_LEVEL <= INFO
	size_t totalImportCount = 0;
	for (const auto& [filePath, importList] : fileImportListList) totalImportCount += importList.size();
	LOG_INFO("Total import count:", totalImportCount);

	size_t resolvedImportCount = 0;
	for (const auto& importStatus : importStatusList)
	{
		LOG_DEBUG(importStatus.filePath.string());
		if (const auto& unresolvedImport = std::get_if<UnresolvedImport>(&importStatus.resolution))
		{
			LOG_DEBUG("  ??", unresolvedImport->unresolvedPath.string());
			(void)unresolvedImport;
		}
		else
		{
			resolvedImportCount++;
			if (const auto& standardImport = std::get_if<StandardImport>(&importStatus.resolution))
			{
				LOG_DEBUG("  ->", standardImport->resolvedStdImport);
				(void)standardImport;
			}
			else if (const auto& resolvedImport = std::get_if<ResolvedImport>(&importStatus.resolution))
			{
				LOG_DEBUG("  ->", resolvedImport->resolvedPath.string());
				(void)resolvedImport;
			}
			else LOG_ERROR("Unknown import status type:", typeid(importStatus.resolution).name());
		}
	}
	LOG_INFO("Import count [resolved / total]:", resolvedImportCount, "/", importStatusList.size());
#else
	(void)fileImportListList;
	(void)importStatusList;
#endif
}
