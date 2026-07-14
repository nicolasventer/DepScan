#include "LanguagesFactory.hpp"
#include "languages/impl/cpp/CppLanguage.hpp"
#include "languages/impl/cpp/TsLanguage.hpp"
#include "languages/interfaces/ILanguage.hpp"
#include "utils/container.hpp"
#include <filesystem>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace languages
{
	LanguagesFactory::LanguagesFactory() noexcept
		: languageList{std::make_shared<impl::ts::TsLanguage>(), std::make_shared<impl::cpp::CppLanguage>()}
	{
		// build comma-separated alias list starting with "auto"
		std::ostringstream oss;
		oss << "auto";
		for (const auto& language : languageList)
			for (const auto& alias : language->getAliasList()) oss << ", " << alias;
		aliasList = oss.str();
	}

	interfaces::ILanguage* LanguagesFactory::findLanguage(
		const std::string& language, const std::filesystem::path& rootScanPath) const
	{
		if (language == "auto")
		{
			// language is auto: use the first language that recognizes the scan root
			for (const auto& lang : languageList)
				if (lang->isCandidate(rootScanPath)) return lang.get();
			return nullptr;
		}
		// match explicit language alias
		for (const auto& lang : languageList)
			if (utils::container::contains(lang->getAliasList(), language)) return lang.get();
		return nullptr;
	}
} // namespace languages
