#pragma once

#include "jwrap/jwrap.hpp"
#include <filesystem>
#include <vector>

namespace jw
{

	// filesystem path stored as a JSON string
	template <> struct Converter<std::filesystem::path>
	{
		static Value encode(const std::filesystem::path& path) { return to_value(path.string()); }

		static std::filesystem::path decode(const Value& value) { return from_json<std::string>(value); }

		static void override_decode(std::filesystem::path& data, const Value& value) { data = decode(value); }

		static Value schema() { return schema::string(); }
	};

} // namespace jw

struct FileImportPathList
{
	// scanned source file
	std::filesystem::path filePath;
	// imports in source order
	std::vector<std::filesystem::path> importPathList;
};
JW_JSON_OBJECT(FileImportPathList, filePath, importPathList)
