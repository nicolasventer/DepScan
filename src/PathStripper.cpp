#include "PathStripper.hpp"
#include <filesystem>

namespace fs = std::filesystem;

PathStripper::PathStripper(const fs::path& path) : basePath(path.lexically_normal()) {}

fs::path PathStripper::strip(const fs::path& path) const { return fs::proximate(path.lexically_normal(), basePath); }

const fs::path& PathStripper::getBasePath() const { return basePath; }
