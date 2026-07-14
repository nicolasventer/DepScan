#pragma once

#include "Config.hpp"
#include "RelaxedAllowMap.hpp"
#include "data/FileImportList.hpp"
#include "data/FileImportPathList.hpp"
#include "data/ImportListByStatus.hpp"
#include "data/ImportStatus.hpp"
#include "data/Output.hpp"
#include "languages/interfaces/ILanguage.hpp"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// log parsed config at debug level
void logConfig(const Config& cfg);

// compute the common ancestor path of all scan globs (wildcards stripped)
[[nodiscard]] std::filesystem::path computeRootPath(const Config& cfg);

// path prefix stripped from output paths: cwd when all scan globs are relative, else rootScanPath.parent_path()
[[nodiscard]] std::filesystem::path computeBasePath(const Config& cfg, const std::filesystem::path& rootScanPath);

// collect scannable files under root that match the language and config filters
[[nodiscard]] std::vector<std::filesystem::path> getFileToScanList(
	const Config& cfg, const std::filesystem::path& rootScanPath, const languages::interfaces::ILanguage& language);

// extract imports from each file using the language resolver
[[nodiscard]] std::vector<FileImportList> getFileImportListList(
	const std::vector<std::filesystem::path>& fileToScanList, const languages::interfaces::ILanguage& language);

// resolve every import in every scanned file
[[nodiscard]] std::vector<ImportStatus> getImportStatusList(
	const Config& cfg, const std::vector<FileImportList>& fileImportListList, const languages::interfaces::ILanguage& language);

void logImportStats(const std::vector<FileImportList>& fileImportListList, const std::vector<ImportStatus>& importStatusList);

// group import resolutions by allowance status
[[nodiscard]] ImportListByStatus getImportListByStatus(
	const Config& cfg, const std::vector<ImportStatus>& importStatusList, const RelaxedAllowMap& relaxedAllowMap);

// map each scanned and allowed imported file to its group path
[[nodiscard]] std::map<std::filesystem::path, std::filesystem::path> getGroupPathMap(const Config& cfg,
	const std::vector<std::filesystem::path>& fileToScanList,
	const std::vector<FileImportPathList>& allowedImportPathListList);

// map each file to its allowed imports
[[nodiscard]] std::map<std::filesystem::path, std::vector<std::filesystem::path>> getAllowedImportListMap(
	const std::vector<FileImportPathList>& allowedImportPathListList);

// map each file and group path to its output reference path (should be used only when bGroupSourceHeader is true)
[[nodiscard]] std::map<std::filesystem::path, std::filesystem::path> getReferencePathMap(
	const std::map<std::filesystem::path, std::filesystem::path>& groupPathMap,
	const std::map<std::filesystem::path, std::vector<std::filesystem::path>>& allowedImportListMap,
	const languages::interfaces::ILanguage& language);

// remap allowed imports through reference paths and handle brother links (c.f. utils::file::tryGetFirstDivergentPaths).
// skip self-imports after remapping; deduplicate (referenceFilePath, referenceImportFilePath) pairs.
[[nodiscard]] std::vector<FileImportPathList> getReferenceAllowedImportPathListList(const Config& cfg,
	const std::vector<FileImportPathList>& allowedImportPathListList,
	const std::map<std::filesystem::path, std::filesystem::path>& referencePathMap);

// serialize scan output as pretty-printed JSON
[[nodiscard]] std::string outputToJsonString(const Output& output);

// render scan output as D2 using the mustache template
[[nodiscard]] std::string outputToD2String(const Output& output, const std::string& d2Template);

// write serialized scan output to stdout or configured output files
void writeOutput(const Config& cfg, const std::string& jsonString, const std::string& d2String);
