#include "json.hpp"
#include "data/FileImportPathList.hpp"
#include "data/Output.hpp"
#include "yyjsonWrap/yyjsonWrap.hpp"
#include <filesystem>
#include <map>
#include <string>

template <> void toJson(MutValueWrapper& value, const std::filesystem::path& data) { value = data.string(); }
template <> std::filesystem::path fromJson(const ValueWrapper& value) { return {static_cast<std::string>(value)}; }

void toJson(MutValueWrapper& value, const std::map<std::filesystem::path, AllowImportGroup>& data)
{
	for (const auto& [key, v] : data) value.set(key.string(), v);
}

std::map<std::filesystem::path, AllowImportGroup> fromJson(const ValueWrapper& value)
{
	std::map<std::filesystem::path, AllowImportGroup> result;
	std::map<std::string, AllowImportGroup> stringMap = value;
	for (const auto& [key, v] : stringMap) result[std::filesystem::path(key)] = v;
	return result;
}

template <> void toJson(MutValueWrapper& value, const FileImportPathList& fileImportPathList)
{
	value.set("filePath", fileImportPathList.filePath);
	value.set("importPathList", fileImportPathList.importPathList);
}

template <> FileImportPathList fromJson(const ValueWrapper& value)
{
	return {.filePath = value["filePath"], .importPathList = value["importPathList"]};
}

template <> void toJson(MutValueWrapper& value, const AllowImportGroup& allowImportGroup)
{
	value.set("allowGroup", allowImportGroup.allowGroup);
	value.set("allowedImportPathList", allowImportGroup.allowedImportPathList);
}

template <> AllowImportGroup fromJson(const ValueWrapper& value)
{
	return {.allowGroup = value["allowGroup"], .allowedImportPathList = value["allowedImportPathList"]};
}

template <> void toJson(MutValueWrapper& value, const Output& output)
{
	value.set("commandLine", output.commandLine);
	value.set("basePath", output.basePath);
	value.set("detectedLanguage", output.detectedLanguage);
	value.set("algoD2", output.algoD2);
	value.set("comment", output.comment);
	value.set("groupPathList", output.groupPathList);
	value.set("unspecifiedFileList", output.unspecifiedFileList);
	value.set("unresolvedFileList", output.unresolvedFileList);
	value.set("referenceAllowedImportPathListList", output.referenceAllowedImportPathListList);
	value.set("forbiddenImportPathListList", output.forbiddenImportPathListList);
	value.set("forbiddenToAllowImportGroupMap", output.forbiddenToAllowImportGroupMap);
	value.set("unresolvedImportPathListList", output.unresolvedImportPathListList);
}

template <> Output fromJson(const ValueWrapper& value)
{
	return {
		.commandLine = value["commandLine"],
		.basePath = value["basePath"],
		.detectedLanguage = value["detectedLanguage"],
		.algoD2 = value["algoD2"],
		.comment = value["comment"],
		.groupPathList = value["groupPathList"],
		.unspecifiedFileList = value["unspecifiedFileList"],
		.unresolvedFileList = value["unresolvedFileList"],
		.referenceAllowedImportPathListList = value["referenceAllowedImportPathListList"],
		.forbiddenImportPathListList = value["forbiddenImportPathListList"],
		.forbiddenToAllowImportGroupMap = value["forbiddenToAllowImportGroupMap"],
		.unresolvedImportPathListList = value["unresolvedImportPathListList"],
	};
}
