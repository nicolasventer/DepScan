#include "Config.hpp"
#include "RelaxedAllowMap.hpp"
#include "assert/assert.h"
#include "data/Output.hpp"
#include "languages/LanguagesFactory.hpp"
#include "mainPipeline.hpp"
#include "utils/file.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
	INIT_LOG_PATH_OFFSET();

	std::string d2Template;
	bool bD2TemplateLoaded = utils::file::tryReadFile("src/d2.mustache", d2Template);
	ASSERT(bD2TemplateLoaded, "Failed to load d2.mustache");

	Config cfg;
	if (!cfg.parseArgs(static_cast<size_t>(argc), argv) || cfg.bHelp)
	{
		// print usage and exit on help or parse failure
		Config::usage(argv[0]);
		return cfg.bHelp ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	logConfig(cfg);

	// scan root (common ancestor of all scan globs)
	const auto rootScanPath = computeRootPath(cfg);
	// path prefix stripped from output paths
	const auto basePath = computeBasePath(cfg, rootScanPath);

	// registry of all languages
	languages::LanguagesFactory languagesFactory;
	// language for the configured alias (or auto-detected)
	auto* language = languagesFactory.findLanguage(cfg.language, rootScanPath);
	if (language == nullptr)
	{
		// report auto-detection failure or unknown language alias
		if (cfg.language == "auto") std::cerr << "Failed to detect language\n";
		else
			std::cerr << "Unknown language: " << cfg.language << ", available languages: " << languagesFactory.getAliasList()
					  << "\n";
		return EXIT_FAILURE;
	}
	// prepare language-specific state (e.g. compiler include paths)
	language->init(rootScanPath);

	// files to scan for imports
	const auto fileToScanList = getFileToScanList(cfg, rootScanPath, *language);
	// imports per file, in source order
	const auto fileImportListList = getFileImportListList(fileToScanList, *language);
	// resolution outcome for every import (resolved, standard, or unresolved)
	const auto importStatusList = getImportStatusList(cfg, fileImportListList, *language);
	logImportStats(fileImportListList, importStatusList);

	RelaxedAllowMap relaxedAllowMap = cfg.getRelaxedAllowMap();

	// imports grouped by resolution and allowance status
	const auto importListByStatus = getImportListByStatus(cfg, importStatusList, relaxedAllowMap);
	LOG_INFO("Import count [allowed / forbidden / unresolved]:",
		importListByStatus.allowedImportList.size(),
		importListByStatus.forbiddenImportList.size(),
		importListByStatus.unresolvedImportList.size());

	// map from each scanned and allowed imported file to its group path
	const auto groupPathMap = getGroupPathMap(cfg, fileToScanList, importListByStatus.allowedImportList);
	// map from each scanned file to its allowed imports
	const auto allowedImportListMap = getAllowedImportListMap(importListByStatus.allowedImportList);
	// map from each file and group path to its output reference path (unchanged when bGroupSourceHeader is false)
	const auto referencePathMap
		= cfg.bGroupSourceHeader ? getReferencePathMap(groupPathMap, allowedImportListMap, *language) : groupPathMap;

	// allowed imports remapped to output reference paths
	const auto referenceAllowedImportList
		= getReferenceAllowedImportPathListList(cfg, importListByStatus.allowedImportList, referencePathMap);

	// scan result for serialization (D2 or JSON output)
	Output output;
	output.setBaseAttributes(static_cast<size_t>(argc), argv, basePath, language->getMainAlias(), cfg.algoD2);
	output.setResolvedFileList(fileToScanList, relaxedAllowMap, referencePathMap);
	output.setAllowedImports(referenceAllowedImportList);
	output.setForbiddenImports(importListByStatus.forbiddenImportList, relaxedAllowMap);
	output.setUnresolvedImportsAndFiles(importListByStatus.unresolvedImportList);
	output.stripAllPath();

	const auto jsonString = outputToJsonString(output);
	const auto d2String = outputToD2String(output, d2Template);
	writeOutput(cfg, jsonString, d2String);

	return EXIT_SUCCESS;
}
