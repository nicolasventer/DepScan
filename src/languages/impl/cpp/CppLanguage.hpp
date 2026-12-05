#pragma once

#include "languages/interfaces/ILanguage.hpp"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace languages::impl::cpp
{
	// C++ language: project detection, #include parsing, filesystem resolution, g++ include paths
	class CppLanguage : public languages::interfaces::ILanguage
	{
	public:
		[[nodiscard]] std::vector<std::string> getAliasList() const override;

		[[nodiscard]] bool isCandidate(const std::filesystem::path& rootScanPath) const override;

		[[nodiscard]] std::string getMainAlias() const override;

		void init(const std::filesystem::path& rootScanPath) override;

		[[nodiscard]] std::vector<std::filesystem::path> getAdditionalResolutionIncludePathList(
			const std::filesystem::path& filePath) const override;

		[[nodiscard]] std::string getComment() const override;

		[[nodiscard]] bool isLanguageFile(const std::filesystem::path& filePath) const override;

		[[nodiscard]] std::vector<std::string> getImportList(const std::filesystem::path& filePath) const override;

		[[nodiscard]] bool resolveImport(const std::filesystem::path& parentPath,
			const std::string& import,
			std::filesystem::path& outResolvedPath) const override;

		[[nodiscard]] bool resolveStdImport(const std::string& import, std::string& outResolvedImport) const override;

		[[nodiscard]] std::filesystem::path getReferencePath(const std::filesystem::path& filePath,
			const std::map<std::filesystem::path, std::vector<std::filesystem::path>>& importListMap) const override;

	private:
		// first compile_commands.json beside rootScanPath, or empty
		[[nodiscard]] static std::filesystem::path findCompileCommandsPath(const std::filesystem::path& rootScanPath);

		// load per-file -I paths from compile_commands.json under rootScanPath
		void loadCompileCommands(const std::filesystem::path& rootScanPath);

		// folders where standard-library headers are searched during resolution
		std::vector<std::string> stdModulePathList;

		// per-file -I paths loaded from compile_commands.json
		std::map<std::filesystem::path, std::vector<std::filesystem::path>> additionalResolutionIncludePathListMap;

		// path of the loaded compile_commands.json; empty otherwise
		std::filesystem::path compileCommandsPath;

		// list of file extensions that are considered C++ source files
		static constexpr auto EXTENSION_LIST = {".cpp", ".h", ".hpp", ".c", ".h", ".cc", ".hh", ".cxx", ".hxx", ".inl"};
	};
} // namespace languages::impl::cpp
