#pragma once

#include "utils/container.hpp"
#include <cstddef>
#include <filesystem>
#include <initializer_list>
#include <string_view>
#include <system_error>

namespace languages
{
	// true when language detection should not recurse into this directory
	[[nodiscard]] inline bool isDetectionSkipDir(std::string_view name)
	{
		if (name.starts_with('.')) return true;
		static constexpr auto SKIP_LIST
			= {"node_modules", "build", "dist", "out", "contrib", "third_party", "third-party", "vendor", "po"};
		return utils::container::contains(SKIP_LIST, name);
	}

	// true when the extension belongs to any supported language
	[[nodiscard]] inline bool isCodeExtension(std::string_view extension)
	{
		static constexpr auto CODE_EXTENSION_LIST = {
			".cpp",
			".h",
			".hpp",
			".c",
			".cc",
			".hh",
			".cxx",
			".hxx",
			".inl",
			".ts",
			".tsx",
			".mts",
			".cts",
			".js",
			".jsx",
			".mjs",
			".cjs",
		};
		return utils::container::contains(CODE_EXTENSION_LIST, extension);
	}

	// true when dir contains any of the marker names (file or directory)
	[[nodiscard]] inline bool hasMarkerFile(
		const std::filesystem::path& dir, std::initializer_list<const char*> markerList)
	{
		std::error_code ec;
		for (const auto* marker : markerList)
			if (std::filesystem::exists(dir / marker, ec) && !ec) return true;
		return false;
	}

	// walk files under root, skipping VCS/build dirs
	// special filenames match immediately; otherwise require a high language-file ratio among the first code files
	template <typename ExtensionList>
	[[nodiscard]] bool browseIsCandidate(const std::filesystem::path& rootScanPath,
		const ExtensionList& languageExtensionList,
		std::initializer_list<const char*> specialFileNameList)
	{
		namespace fs = std::filesystem;

		static constexpr size_t BROWSE_LIMIT = 10;
		static constexpr size_t VISIT_LIMIT = 256;
		static constexpr size_t VALID_FILE_THRESHOLD = 8;
		size_t browsedCount = 0;
		size_t visitCount = 0;
		size_t validFileCount = 0;

		std::error_code ec;
		for (auto it = fs::recursive_directory_iterator(rootScanPath, fs::directory_options::skip_permission_denied, ec);
			 it != fs::recursive_directory_iterator() && !ec; it.increment(ec))
		{
			if (it->is_directory(ec) && !ec)
			{
				if (isDetectionSkipDir(it->path().filename().string())) it.disable_recursion_pending();
				continue;
			}
			if (!it->is_regular_file(ec) || ec) continue;

			++visitCount;
			const auto filename = it->path().filename().string();
			if (utils::container::contains(specialFileNameList, filename)) return true;

			const auto extension = it->path().extension().string();
			if (!isCodeExtension(extension))
			{
				if (visitCount >= VISIT_LIMIT) break;
				continue;
			}

			++browsedCount;
			if (utils::container::contains(languageExtensionList, extension)) ++validFileCount;
			if (browsedCount >= BROWSE_LIMIT || visitCount >= VISIT_LIMIT) break;
		}
		return validFileCount >= VALID_FILE_THRESHOLD;
	}
} // namespace languages
