#pragma once

#include <filesystem>
#include <string>
#include <variant>

// import that could not be resolved to a file on disk
struct UnresolvedImport
{
	// unresolvedPath = importing file parent path + import name
	// (ex: src/utils/file.hpp failed to resolve 'interface/myInterface.hpp' -> src/utils/interface/myInterface.hpp)
	std::filesystem::path unresolvedPath;
};

// import resolved as a standard-library import
struct StandardImport
{
	// resolvedStdImport = import name detected in source (the import string)
	std::string resolvedStdImport;
};

// import resolved to a concrete file on disk
struct ResolvedImport
{
	// absolute path to the imported file
	std::filesystem::path resolvedPath;
};

// outcome of resolving one import in one source file
struct ImportStatus
{
	// file that performs the import
	std::filesystem::path filePath;
	// resolution result
	std::variant<UnresolvedImport, StandardImport, ResolvedImport> resolution;
};
