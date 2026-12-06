#pragma once

#include "jwrap/jwrap.hpp"
#include "RelaxedAllowMap.hpp"
#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

// DepScan runtime configuration.
// Public fields; set only via parseArgs.
struct Config
{
	// scan globs (positional arguments)
	std::vector<std::string> scanGlobList;
	// globs excluded from scanning (e.g. vendored libraries)
	std::vector<std::string> excludeScanGlobList;
	// globs force-included despite an exclude
	std::vector<std::string> forceIncludeScanGlobList;
	// extra include paths for import resolution (like -I)
	std::vector<std::filesystem::path> resolutionIncludePathList;
	// allowed import rules: source glob -> target globs
	std::map<std::string, std::vector<std::string>> allowImportListMap;
	// globs used to group files in output
	std::vector<std::string> groupGlobList;
	// output file paths (empty means stdout)
	std::vector<std::filesystem::path> outputPathList;

	// language to scan: auto, cpp, typescript, ... (default: auto)
	std::string language = "auto";
	// D2 layout algorithm: dagre, elk, or tala (default: dagre)
	std::string algoD2 = "dagre";

	// include standard-library imports in output (default: false)
	bool bKeepStdInOutput = false;
	// write JSON to stdout instead of D2 (default: false)
	bool bUseJsonForStdOutput = false;
	// link only between files in the same folder (default: false)
	bool bBrotherLinks = false;
	// merge source with its companion header in output (default: false).
	// e.g. .cpp with .hpp, or .tsx with .module.css -- same basename, different extension
	bool bGroupSourceHeader = false;
	// omit unresolved imports from output (default: false).
	// use only when unresolved imports are expected and harmless
	bool bExcludeUnresolved = false;
	// print pipeline steps and progress to stderr (default: false)
	bool bVerbose = false;
	// print help and exit (default: false)
	bool bHelp = false;

	// parse argv into this config; return false on error
	bool parseArgs(size_t argc, char* argv[]);

	// print usage text to stderr
	static void usage(const char* prog);

	// true when the file should be scanned (force-include, or matched by a scan glob and not excluded)
	[[nodiscard]] bool bFileShouldBeScanned(const std::filesystem::path& filePath) const;

	// true when the path matches an exclude glob without matching a force-include glob, false otherwise
	[[nodiscard]] bool isFileExcluded(const std::filesystem::path& filePath) const;

	// build a RelaxedAllowMap from allowedIncludeListMap (string globs -> GlobMatcher)
	[[nodiscard]] RelaxedAllowMap getRelaxedAllowMap() const;

	// group path used for a file in output
	[[nodiscard]] std::filesystem::path getGroupPath(const std::filesystem::path& filePath) const;

private:
	// true when the path matches a scan glob
	[[nodiscard]] bool isFileIncluded(const std::filesystem::path& filePath) const;
};
JW_JSON_OBJECT(Config,
	scanGlobList,
	excludeScanGlobList,
	forceIncludeScanGlobList,
	resolutionIncludePathList,
	allowImportListMap,
	groupGlobList,
	outputPathList,
	language,
	algoD2,
	bKeepStdInOutput,
	bUseJsonForStdOutput,
	bBrotherLinks,
	bGroupSourceHeader,
	bExcludeUnresolved,
	bVerbose,
	bHelp)