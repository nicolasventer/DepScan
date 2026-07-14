#pragma once

#include "yyjsonWrap/yyjsonWrap.hpp"
#include <filesystem>
#include <map>

struct FileImportPathList;
struct AllowImportGroup;
struct Output;

// JSON serialization for std::filesystem::path (stored as string)
template <> void toJson(MutValueWrapper& value, const std::filesystem::path& data);
template <> std::filesystem::path fromJson(const ValueWrapper& value);

// JSON serialization for std::map<std::filesystem::path, T>
void toJson(MutValueWrapper& value, const std::map<std::filesystem::path, AllowImportGroup>& data);
std::map<std::filesystem::path, AllowImportGroup> fromJson(const ValueWrapper& value);

template <> void toJson(MutValueWrapper& value, const FileImportPathList& fileImportPathList);
template <> FileImportPathList fromJson(const ValueWrapper& value);
template <> void toJson(MutValueWrapper& value, const AllowImportGroup& allowImportGroup);
template <> AllowImportGroup fromJson(const ValueWrapper& value);
template <> void toJson(MutValueWrapper& value, const Output& output);
template <> Output fromJson(const ValueWrapper& value);
