#pragma once

#include <filesystem>

// path stripper; base path is normalized on construction
class PathStripper
{
public:
	explicit PathStripper(const std::filesystem::path& basePath);

	// path relative to basePath for output; unchanged when not under basePath
	[[nodiscard]] std::filesystem::path strip(const std::filesystem::path& path) const;

	[[nodiscard]] const std::filesystem::path& getBasePath() const;

private:
	std::filesystem::path basePath;
};
