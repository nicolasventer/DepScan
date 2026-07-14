#pragma once

#include "languages/interfaces/ILanguage.hpp"
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace languages
{
	// registry of built-in languages
	class LanguagesFactory
	{
	public:
		LanguagesFactory() noexcept;

		// select a language by alias or auto-detection
		// returns nullptr when none matches
		// caller must call init() on the returned language
		[[nodiscard]] interfaces::ILanguage* findLanguage(
			const std::string& language, const std::filesystem::path& rootScanPath) const;

		// comma-separated list of supported language aliases
		[[nodiscard]] std::string getAliasList() const { return aliasList; }

	private:
		std::vector<std::shared_ptr<interfaces::ILanguage>> languageList;
		// precomputed alias string for usage and error messages
		std::string aliasList;
	};
} // namespace languages
