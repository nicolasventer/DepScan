#pragma once

#include "languages/interfaces/ILanguage.hpp"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace languages::impl::ts
{
	// Typescript language: project detection, #include parsing, filesystem resolution, g++ include paths
	class TsLanguage : public languages::interfaces::ILanguage
	{
	public:
		// list of file extensions that are considered C++ source files
		static constexpr auto EXTENSION_LIST = {".ts", ".tsx", ".mts", ".cts", ".js", ".jsx", ".mjs", ".cjs"};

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
		std::filesystem::path nodeModulesPath;
		std::map<std::filesystem::path, std::vector<std::filesystem::path>> pathListMap; // key: alias path, value: path list
	};
} // namespace languages::impl::ts
