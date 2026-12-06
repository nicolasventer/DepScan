#include "Config.hpp"
#include "RelaxedAllowMap.hpp"
#include "Verbose.hpp"
#include "data/Output.hpp"
#include "languages/LanguagesFactory.hpp"
#include "mainPipeline.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

int main(int argc, char* argv[])
{
	INIT_LOG_PATH_OFFSET();

	static const char D2_TEMPLATE[] = {
#embed "d2.mustache"
		, 0};

	Config cfg;
	if (!cfg.parseArgs(static_cast<size_t>(argc), argv) || cfg.bHelp)
	{
		// print usage and exit on help or parse failure
		Config::usage(argv[0]);
		return cfg.bHelp ? EXIT_SUCCESS : EXIT_FAILURE;
	}

	Verbose::get().setEnabled(cfg.bVerbose);
	logConfig(cfg);

	// scan root (common ancestor of all scan globs)
	const auto rootScanPath = computeRootPath(cfg);
	// path prefix stripped from output paths
	const auto basePath = computeBasePath(cfg, rootScanPath);

	// registry of all languages
	languages::LanguagesFactory languagesFactory;
	// language for the configured alias (or auto-detected)
	Verbose::get().step("Detecting language");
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
	Verbose::get().step("Initializing language");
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
	Verbose::get().step("Grouping files");
	const auto groupPathMap = getGroupPathMap(cfg, fileToScanList, importListByStatus.allowedImportList);
	// map from each scanned file to its allowed imports
	const auto allowedImportListMap = getAllowedImportListMap(importListByStatus.allowedImportList);
	// map from each file and group path to its output reference path (unchanged when bGroupSourceHeader is false)
	const auto referencePathMap
		= cfg.bGroupSourceHeader ? getReferencePathMap(groupPathMap, allowedImportListMap, *language) : groupPathMap;

	// allowed imports remapped to output reference paths
	Verbose::get().step("Remapping imports");
	const auto referenceAllowedImportList
		= getReferenceAllowedImportPathListList(cfg, importListByStatus.allowedImportList, referencePathMap);

	// scan result for serialization (D2 or JSON output)
	Verbose::get().step("Building output");
	Output output;
	output.setBaseAttributes(
		static_cast<size_t>(argc), argv, basePath, language->getMainAlias(), cfg.algoD2, language->getComment());
	output.setResolvedFileList(fileToScanList, relaxedAllowMap, referencePathMap);
	output.setAllowedImports(referenceAllowedImportList);
	output.setForbiddenImports(importListByStatus.forbiddenImportList, relaxedAllowMap);
	output.setUnresolvedImportsAndFiles(importListByStatus.unresolvedImportList);
	output.stripAllPath();

	Verbose::get().step("Rendering output");
	const auto jsonString = outputToJsonString(output);
	const auto d2String = outputToD2String(output, D2_TEMPLATE);
	writeOutput(cfg, jsonString, d2String);
	Verbose::get().end();

	return EXIT_SUCCESS;
}
