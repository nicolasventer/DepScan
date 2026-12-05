#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace languages::interfaces
{
	// language detection, import extraction, resolution, and output naming
	class ILanguage
	{
	public:
		ILanguage() = default;
		ILanguage(const ILanguage&) = default;
		ILanguage(ILanguage&&) = delete;
		ILanguage& operator=(const ILanguage&) = default;
		ILanguage& operator=(ILanguage&&) = delete;
		virtual ~ILanguage() = default;

		// language aliases accepted by --lang
		[[nodiscard]] virtual std::vector<std::string> getAliasList() const = 0;

		// true when the scan root looks like a project in this language
		[[nodiscard]] virtual bool isCandidate(const std::filesystem::path& rootScanPath) const = 0;

		// get the main alias for the language
		[[nodiscard]] virtual std::string getMainAlias() const = 0;

		// prepare language state from the scan root (e.g. query compiler include paths)
		virtual void init(const std::filesystem::path& rootScanPath) = 0;

		// extra include paths for this file; empty when none were loaded
		[[nodiscard]] virtual std::vector<std::filesystem::path> getAdditionalResolutionIncludePathList(
			const std::filesystem::path& filePath) const = 0;

		// note added to the scan output; empty when the language has nothing to add
		[[nodiscard]] virtual std::string getComment() const = 0;

		// true when the file should be scanned for imports
		[[nodiscard]] virtual bool isLanguageFile(const std::filesystem::path& filePath) const = 0;

		// extract import names from a source file, in source order
		[[nodiscard]] virtual std::vector<std::string> getImportList(const std::filesystem::path& filePath) const = 0;

		// resolve a quoted import relative to parentPath; write result to outResolvedPath
		[[nodiscard]] virtual bool resolveImport(
			const std::filesystem::path& parentPath, const std::string& import, std::filesystem::path& outResolvedPath) const = 0;

		// resolve a standard-library import
		[[nodiscard]] virtual bool resolveStdImport(const std::string& import, std::string& outResolvedImport) const = 0;

		// output reference path for a file when bGroupSourceHeader is true
		// e.g. Main.tsx -> Main, include/myFile.hpp -> include/myFile, src/myFile.cpp -> include/myFile
		[[nodiscard]] virtual std::filesystem::path getReferencePath(const std::filesystem::path& filePath,
			const std::map<std::filesystem::path, std::vector<std::filesystem::path>>& importListMap) const = 0;
	};
} // namespace languages::interfaces
