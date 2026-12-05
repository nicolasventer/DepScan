#include "Config.hpp"
#include "GlobMatcher.hpp"
#include "RelaxedAllowMap.hpp"
#include "utils/json.hpp" // IWYU pragma: keep
#include "utils/str.hpp"
#include "yyjsonWrap/yyjsonWrap.hpp"
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <lyra/lyra.hpp>
#include <string>
#include <vector>

bool Config::parseArgs(size_t argc, char* argv[])
{
	// normalize argv: strip quotes, lowercase options
	std::vector<std::string> argList(argc);
	for (size_t i = 0; i < argc; ++i)
		argList[i] = argv[i][0] == '-' ? utils::str::toLower(argv[i]) : utils::str::removeQuotes(argv[i]);

	// -e: exclude glob, or !glob to force-include
	auto parseExclude = [&](const std::string& source)
	{
		if (source.front() == '!') forceIncludeScanGlobList.emplace_back(source.substr(1));
		else excludeScanGlobList.emplace_back(source);
		return lyra::parser_result::ok(lyra::parser_result_type::matched);
	};
	// -a: allowed import rule (from:to_1,to_2,...)
	auto parseAllowed = [&](const std::string& source)
	{
		auto parts = utils::str::split(source, ':');
		if (parts.size() != 2)
			return lyra::parser_result::error(
				lyra::parser_result_type::no_match, std::string("Expected format: from:to_1,to_2,... but got: ") + source);
		const auto& from = std::string(parts[0]);
		const auto& toList = parts[1];
		auto& includeList = allowImportListMap[from];
		auto toListParts = utils::str::split(toList, ',');
		for (const auto& to : toListParts)
			if (!to.empty()) includeList.emplace_back(to);
		return lyra::parser_result::ok(lyra::parser_result_type::matched);
	};
	// -i: resolution include path (stored as absolute)
	auto parseResolutionIncludePath = [&](const std::string& source)
	{
		resolutionIncludePathList.push_back(std::filesystem::absolute(source));
		return lyra::parser_result::ok(lyra::parser_result_type::matched);
	};
	// -o: output file path (stored as absolute)
	auto parseOutputPath = [&](const std::string& source)
	{
		outputPathList.push_back(std::filesystem::absolute(source));
		return lyra::parser_result::ok(lyra::parser_result_type::matched);
	};
	// positional scan glob (reject values that look like options)
	auto parseScanGlob = [&](const std::string& source)
	{
		if (source.front() == '-')
			return lyra::parser_result::error(lyra::parser_result_type::no_match, std::string("Unknown option: ") + source);
		scanGlobList.emplace_back(source);
		return lyra::parser_result::ok(lyra::parser_result_type::matched);
	};
	// cardinality (min, max); max 0 means unbounded
	// clang-format off
	auto cli = lyra::opt(parseExclude, "exclude_scan_glob")["-e"]["--exclude"].cardinality(0, 0)
			 | lyra::opt(parseResolutionIncludePath, "resolution_include_path")["-i"]["--include"].cardinality(0, 0)
			 | lyra::opt(parseAllowed, "from:to_1,to_2,...:...")["-a"]["--allowed"].cardinality(0, 0)
			 | lyra::opt(parseOutputPath, "output_path")["-o"]["--output"].cardinality(0, 0)
			 | lyra::opt(groupGlobList, "group_glob")["-g"]["--group"].cardinality(0, 0)
			 | lyra::opt(language, "language")["--lang"]
			 | lyra::opt(algoD2, "d2_algo")["--d2-algo"].choices("dagre", "elk", "tala")
			 | lyra::opt(bKeepStdInOutput)["--std"]
			 | lyra::opt(bUseJsonForStdOutput)["--json"]
			 | lyra::opt(bBrotherLinks)["--brother-links"]
			 | lyra::opt(bGroupSourceHeader)["--group-source-header"]
			 | lyra::opt(bExcludeUnresolved)["--exclude-unresolved"]
			 | lyra::opt(bVerbose)["-v"]["--verbose"]
			 | lyra::opt(bHelp)["-h"]["--help"]
			 // positional scan globs come after all options
			 | lyra::arg(parseScanGlob, "scan_glob").cardinality(1, 0);
	// clang-format on
	auto result = cli.parse(lyra::args(argList.begin(), argList.end()));
	if (!result)
	{
		std::cerr << result.message() << "\n";
		return false;
	}
	return true;
}

void Config::usage(const char* prog)
{
	std::cerr << "Usage: " << prog << " [options] <scan_glob> [scan_glob ...]\n"
			  << "\n"
			  << "Scan globs (positional): files, directories, or glob patterns; may be repeated\n"
			  << "\n"
			  << "Scan filters:\n"
			  << "  -e <glob>                   Exclude glob for scanning (folder, file, or pattern); may be repeated\n"
			  << "  -e !<glob>                  Keep glob for scanning even if it lies under an exclude\n"
			  << "\n"
			  << "Resolution:\n"
			  << "  -i <path>                   Add include path for resolution (folder or file); may be repeated\n"
			  << "  For C++, auto use of compile_commands.json include path for resolution\n"
			  << "  -a, --allowed <from>:<to_1>,<to_2>,...\n"
			  << "    Specify that <from> may include <to_1>, <to_2>, ...; <from> and <to_i> are globs; may be repeated\n"
			  << "\n"
			  << "Output:\n"
			  << "  -o <file>                    Write output to file; may be repeated; .json -> JSON, else D2\n"
			  << "  --json                       Use JSON for stdout (default: D2)\n"
			  << "  --std                        Include standard library headers in output (default: false)\n"
			  << "  --d2-algo <algo>             Algorithm to use for D2 (dagre, elk, tala; default: dagre)\n"
			  << "  --exclude-unresolved         Exclude unresolved dependencies from output (default: false)\n"
			  << "Transforms:\n"
			  << "  --brother-links              Make links always between elements in the same folder (default: false)\n"
			  << "  --group-source-header        Group source with its corresponding header file (default: false)\n"
			  << "  -g, --group <glob>           Gather files by group glob; may be repeated\n"
			  << "\n"
			  << "Language:\n"
			  << "  --lang <lang>                Language to scan (cpp, typescript; default: auto)\n"
			  << "\n"
			  << "Glob syntax:\n"
			  << "  '?'  matches any single character\n"
			  << "  '*'  matches within one path segment\n"
			  << "  '**' matches across segments\n"
			  << "\n"
			  << "  - Note: glob patterns must be quoted to avoid shell expansion\n"
			  << "\n"
			  << "  -v, --verbose               Print scan steps and progress\n"
			  << "  -h, --help                  Print this help\n";
}

bool Config::bFileShouldBeScanned(const std::filesystem::path& filePath) const
{
	if (isFileExcluded(filePath)) return false;
	return isFileIncluded(filePath);
}

bool Config::isFileIncluded(const std::filesystem::path& filePath) const
{
	for (const auto& scanGlob : scanGlobList)
		if (GlobMatcher(scanGlob).match(filePath)) return true;
	return false;
}

RelaxedAllowMap Config::getRelaxedAllowMap() const
{
	RelaxedAllowMap relaxedAllowMap;
	for (const auto& [from, toList] : allowImportListMap)
		for (const auto& to : toList) relaxedAllowMap.allowImportListMap[GlobMatcher(from)].emplace_back(to);
	return relaxedAllowMap;
}

std::filesystem::path Config::getGroupPath(const std::filesystem::path& filePath) const
{
	for (const auto& groupGlob : groupGlobList)
		if (GlobMatcher(groupGlob).match(filePath))
		{
			LOG_DEBUG("Group for", filePath.string(), "is", groupGlob);
			return std::filesystem::absolute(groupGlob);
		}
	return filePath;
}

bool Config::isFileExcluded(const std::filesystem::path& filePath) const
{
	// check force-include globs
	for (const auto& forceIncludeScanGlob : forceIncludeScanGlobList)
		if (GlobMatcher(forceIncludeScanGlob).match(filePath)) return false;
	// check exclude globs
	for (const auto& excludeScanGlob : excludeScanGlobList)
		if (GlobMatcher(excludeScanGlob).match(filePath)) return true;
	return false;
}

template <> void toJson(MutValueWrapper& value, const Config& config)
{
	value.set("scanGlobList", config.scanGlobList);
	value.set("excludeScanGlobList", config.excludeScanGlobList);
	value.set("forceIncludeScanGlobList", config.forceIncludeScanGlobList);
	value.set("resolutionIncludePathList", config.resolutionIncludePathList);
	value.set("allowImportListMap", config.allowImportListMap);
	value.set("groupGlobList", config.groupGlobList);
	value.set("outputPathList", config.outputPathList);
	value.set("language", config.language);
	value.set("algoD2", config.algoD2);
	value.set("bKeepStdInOutput", config.bKeepStdInOutput);
	value.set("bUseJsonForStdOutput", config.bUseJsonForStdOutput);
	value.set("bBrotherLinks", config.bBrotherLinks);
	value.set("bGroupSourceHeader", config.bGroupSourceHeader);
	value.set("bExcludeUnresolved", config.bExcludeUnresolved);
	value.set("bVerbose", config.bVerbose);
	value.set("bHelp", config.bHelp);
}

template <> Config fromJson(const ValueWrapper& value)
{
	return {.scanGlobList = value["scanGlobList"],
		.excludeScanGlobList = value["excludeScanGlobList"],
		.forceIncludeScanGlobList = value["forceIncludeScanGlobList"],
		.resolutionIncludePathList = value["resolutionIncludePathList"],
		.allowImportListMap = value["allowImportListMap"],
		.groupGlobList = value["groupGlobList"],
		.outputPathList = value["outputPathList"],
		.language = value["language"],
		.algoD2 = value["algoD2"],
		.bKeepStdInOutput = value["bKeepStdInOutput"],
		.bUseJsonForStdOutput = value["bUseJsonForStdOutput"],
		.bBrotherLinks = value["bBrotherLinks"],
		.bGroupSourceHeader = value["bGroupSourceHeader"],
		.bExcludeUnresolved = value["bExcludeUnresolved"],
		.bVerbose = value["bVerbose"],
		.bHelp = value["bHelp"]};
};