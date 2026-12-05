#include "d2.hpp"
#include "data/FileImportPathList.hpp"
#include "data/Output.hpp"
#include "utils/container.hpp"
#include "utils/file.hpp"
#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <mustache/mstch.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace utils::d2
{
	namespace
	{
		// temporarily disable default HTML-escaping of {{ }}
		struct EscapeGuard
		{
			// store current escape function
			EscapeGuard() : prevEscape(mstch::config::escape)
			{
				// replace with identity function
				mstch::config::escape = [](const std::string& value) { return value; };
			}
			~EscapeGuard() { mstch::config::escape = prevEscape; }
			EscapeGuard(const EscapeGuard&) = default;
			EscapeGuard(EscapeGuard&&) = delete;
			EscapeGuard& operator=(const EscapeGuard&) = default;
			EscapeGuard& operator=(EscapeGuard&&) = delete;

			std::function<std::string(const std::string&)> prevEscape;
		};

		// .replace(/\\\n/g, "")
		std::string removeBackslashNewlines(std::string_view str)
		{
			std::string result;
			result.reserve(str.size());
			for (size_t i = 0; i < str.size(); ++i)
			{
				if (str[i] == '\\' && i + 1 < str.size() && str[i + 1] == '\n')
				{
					++i;
					continue;
				}
				result += str[i];
			}
			return result;
		}

		// template may use CRLF; Windows text-mode ofstream turns \n into \r\n and doubles existing \r
		std::string normalizeLineEndings(std::string_view str)
		{
			std::string result;
			result.reserve(str.size());
			for (size_t i = 0; i < str.size(); ++i)
			{
				if (str[i] == '\r')
				{
					result += '\n';
					if (i + 1 < str.size() && str[i + 1] == '\n') ++i;
				}
				else result += str[i];
			}
			return result;
		}

		mstch::node pathListToNode(const std::vector<std::filesystem::path>& pathList)
		{
			mstch::array result;
			result.reserve(pathList.size());
			for (const auto& path : pathList) result.emplace_back(file::pathToDotted(path));
			return mstch::node{mstch::array_wrapper{result}};
		}

		mstch::node fileImportPathListListToNode(const std::vector<FileImportPathList>& fileImportPathListList)
		{
			mstch::array result;
			for (const auto& fileImportPathList : fileImportPathListList)
			{
				const std::string filePath = file::pathToDotted(fileImportPathList.filePath);
				for (const auto& importPath : fileImportPathList.importPathList)
					result.emplace_back(mstch::map_wrapper{mstch::map{
						{"filePath", filePath},
						{"importPath", file::pathToDotted(importPath)},
					}});
			}
			return mstch::node{mstch::array_wrapper{std::move(result)}};
		}

		mstch::node forbiddenFileImportPathListToNode(const FileImportPathList& fileImportPathList,
			const std::map<std::filesystem::path, AllowImportGroup>& forbiddenToAllowImportGroupMap)
		{
			const std::string filePath = file::pathToDotted(fileImportPathList.filePath);
			const std::string fileName = file::pathToDotted(fileImportPathList.filePath.filename());

			const auto& allowImportGroup = forbiddenToAllowImportGroupMap.at(fileImportPathList.filePath);
			const std::string allowGroup = allowImportGroup.allowGroup.string();
			const std::vector<std::filesystem::path> allowGroupPathList = allowImportGroup.allowedImportPathList;
			const std::string allowGroupPathListString = utils::container::join(allowGroupPathList, ", ");

			mstch::array importEdgeList;
			importEdgeList.reserve(fileImportPathList.importPathList.size());
			for (const auto& importPath : fileImportPathList.importPathList)
				importEdgeList.emplace_back(mstch::map_wrapper{mstch::map{
					{"filePath", filePath},
					{"importPath", file::pathToDotted(importPath)},
				}});

			return mstch::node{mstch::map_wrapper{mstch::map{{"filePath", filePath},
				{"fileName", fileName},
				{"allowGroup", allowGroup},
				{"allowGroupPathList", allowGroupPathListString},
				{"importEdgeList", mstch::node{mstch::array_wrapper{std::move(importEdgeList)}}}}}};
		}

		mstch::node forbiddenFileImportPathListListToNode(const std::vector<FileImportPathList>& fileImportPathListList,
			const std::map<std::filesystem::path, AllowImportGroup>& forbiddenToAllowImportGroupMap)
		{
			mstch::array result;
			result.reserve(fileImportPathListList.size());
			for (const auto& fileImportPathList : fileImportPathListList)
				result.emplace_back(forbiddenFileImportPathListToNode(fileImportPathList, forbiddenToAllowImportGroupMap));
			return mstch::node{mstch::array_wrapper{std::move(result)}};
		}

		mstch::node outputToNode(const Output& output)
		{
			const bool hasUnspecified = !output.unspecifiedFileList.empty();

			return mstch::node{mstch::map_wrapper{mstch::map{
				{"commandLine", utils::container::join(output.commandLine, " ")},
				{"basePath", output.basePath.string()},
				{"detectedLanguage", output.detectedLanguage},
				{"algoD2", output.algoD2},
				{"comment", output.comment},
				{"hasUnspecified", hasUnspecified},
				{"groupPathList", pathListToNode(output.groupPathList)},
				{"unspecifiedFileList", pathListToNode(output.unspecifiedFileList)},
				{"unresolvedFileList", pathListToNode(output.unresolvedFileList)},
				{"referenceAllowedImportPathListList", fileImportPathListListToNode(output.referenceAllowedImportPathListList)},
				{"forbiddenImportPathListList",
					forbiddenFileImportPathListListToNode(
						output.forbiddenImportPathListList, output.forbiddenToAllowImportGroupMap)},
				{"unresolvedImportPathListList", fileImportPathListListToNode(output.unresolvedImportPathListList)},
			}}};
		}
	} // namespace

	std::string render(const Output& output, const std::string& templateContent)
	{
		const EscapeGuard escapeGuard; // restored when render() returns
		return removeBackslashNewlines(normalizeLineEndings(mstch::render(templateContent, outputToNode(output))));
	}

} // namespace utils::d2
