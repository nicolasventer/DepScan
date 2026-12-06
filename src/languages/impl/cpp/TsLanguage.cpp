#include "TsLanguage.hpp"
#include "jwrap/jwrap.hpp"
#include "languages/detection.hpp"
#include "utils/file.hpp"
#include "utils/str.hpp"
#include <array>
#include <cctype>
#include <cstddef>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace languages::impl::ts
{
	namespace detail
	{
		static void skipLeadingWs(std::string_view& s)
		{
			const auto first = s.find_first_not_of(" \t\r\n");
			if (first == std::string_view::npos) s = {};
			else s = s.substr(first);
		}

		static void skipLeadingTrivia(std::string_view& s)
		{
			for (;;)
			{
				skipLeadingWs(s);
				if (s.starts_with("//"))
				{
					const auto end = s.find('\n');
					if (end == std::string_view::npos)
					{
						s = {};
						return;
					}
					s = s.substr(end);
					continue;
				}
				if (s.starts_with("/*"))
				{
					const auto end = s.find("*/");
					if (end == std::string_view::npos)
					{
						s = {};
						return;
					}
					s = s.substr(end + 2);
					continue;
				}
				break;
			}
		}

		static bool skipComment(std::string_view content, size_t& i)
		{
			if (i + 1 >= content.size() || content[i] != '/') return false;
			if (content[i + 1] == '/')
			{
				i += 2;
				while (i < content.size() && content[i] != '\n') ++i;
				return true;
			}
			if (content[i + 1] == '*')
			{
				i += 2;
				while (i + 1 < content.size())
				{
					if (content[i] == '*' && content[i + 1] == '/')
					{
						i += 2;
						return true;
					}
					++i;
				}
				i = content.size();
				return true;
			}
			return false;
		}

		static bool isIdentChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

		static bool isWordAt(std::string_view s, size_t pos, std::string_view word, std::string_view* sWithoutWord = nullptr)
		{
			if (pos + word.size() > s.size()) return false;
			if (!s.substr(pos, word.size()).starts_with(word)) return false;
			if (pos > 0 && isIdentChar(s[pos - 1])) return false;
			if (pos + word.size() < s.size() && isIdentChar(s[pos + word.size()])) return false;
			if (sWithoutWord != nullptr) *sWithoutWord = s.substr(pos + word.size());
			return true;
		}

		static std::optional<std::string_view> parseQuotedString(std::string_view& rest)
		{
			skipLeadingTrivia(rest);
			if (rest.empty()) return std::nullopt;
			const char quote = rest.front();
			if (quote != '\'' && quote != '"') return std::nullopt;

			size_t i = 1;
			while (i < rest.size())
			{
				if (rest[i] == '\\')
				{
					i += 2;
					continue;
				}
				if (rest[i] == quote)
				{
					const auto result = rest.substr(1, i - 1);
					rest = rest.substr(i + 1);
					return result;
				}
				++i;
			}
			return std::nullopt;
		}

		static void skipStringLiteral(std::string_view segment, size_t& i)
		{
			const char quote = segment[i];
			++i;
			while (i < segment.size())
			{
				if (segment[i] == '\\')
				{
					i += 2;
					continue;
				}
				if (segment[i] == quote)
				{
					++i;
					return;
				}
				++i;
			}
		}

		static void skipTemplateLiteral(std::string_view segment, size_t& i)
		{
			++i;
			while (i < segment.size())
			{
				if (segment[i] == '\\')
				{
					i += 2;
					continue;
				}
				if (segment[i] == '`')
				{
					++i;
					return;
				}
				++i;
			}
		}

		static std::optional<std::string_view> findFromClauseModule(std::string_view rest)
		{
			size_t i = 0;
			int braceDepth = 0;
			std::string_view afterFrom;
			while (i < rest.size())
			{
				if (skipComment(rest, i)) continue;

				const char c = rest[i];
				if (c == '\'' || c == '"')
				{
					skipStringLiteral(rest, i);
					continue;
				}
				if (c == '`')
				{
					skipTemplateLiteral(rest, i);
					continue;
				}
				if (c == '{')
				{
					++braceDepth;
					++i;
					continue;
				}
				if (c == '}')
				{
					if (braceDepth > 0) --braceDepth;
					++i;
					continue;
				}
				if (braceDepth == 0 && isWordAt(rest, i, "from", &afterFrom))
				{
					if (const auto path = parseQuotedString(afterFrom)) return path;
				}
				if (c == ';') break;
				++i;
			}
			return std::nullopt;
		}

		static std::optional<std::string_view> parseStaticImport(std::string_view rest)
		{
			skipLeadingTrivia(rest);
			if (isWordAt(rest, 0, "typeof", &rest) || isWordAt(rest, 0, "type", &rest)) skipLeadingTrivia(rest);

			if (!rest.empty() && (rest.front() == '\'' || rest.front() == '"')) return parseQuotedString(rest);

			return findFromClauseModule(rest);
		}

		static std::optional<std::string_view> parseDynamicImport(std::string_view rest)
		{
			skipLeadingTrivia(rest);
			if (rest.empty() || rest.front() != '(') return std::nullopt;
			rest.remove_prefix(1);
			return parseQuotedString(rest);
		}

		static std::optional<std::string_view> parseRequireImport(std::string_view rest)
		{
			skipLeadingTrivia(rest);
			if (rest.empty() || rest.front() != '(') return std::nullopt;
			rest.remove_prefix(1);
			return parseQuotedString(rest);
		}

		static std::vector<std::string> getIncludeList(std::string_view contentView)
		{
			std::vector<std::string> importList;
			std::string_view rest;

			for (size_t i = 0; i < contentView.size(); ++i)
			{
				if (skipComment(contentView, i)) continue;

				const char c = contentView[i];
				if (c == '\'' || c == '"')
				{
					skipStringLiteral(contentView, i);
					continue;
				}
				if (c == '`')
				{
					skipTemplateLiteral(contentView, i);
					continue;
				}

				if (isWordAt(contentView, i, "import", &rest))
				{
					skipLeadingTrivia(rest);
					if (!rest.empty() && rest.front() == '.') continue;

					std::optional<std::string_view> path;
					if (!rest.empty() && rest.front() == '(') path = parseDynamicImport(rest);
					else path = parseStaticImport(rest);

					if (path && !path->empty()) importList.emplace_back(*path);
					continue;
				}

				if (isWordAt(contentView, i, "require", &rest))
				{
					if (const auto path = parseRequireImport(rest))
						if (!path->empty()) importList.emplace_back(*path);
				}
			}

			return importList;
		}

		static std::optional<std::string> getExportTargetString(const jw::Value& val)
		{
			if (val.is_string()) return val.get<std::string>();
			if (!val.is_object()) return std::nullopt;

			static constexpr std::array<const char*, 4> CONDITION_KEYS = {"default", "import", "require", "node"};
			for (const char* key : CONDITION_KEYS)
			{
				if (!val.has_key(key)) continue;
				if (const auto target = getExportTargetString(val[key])) return target;
			}
			return std::nullopt;
		}

		static bool resolveFromPackageJson(
			const std::filesystem::path& packageDir, const std::string& exportKey, std::filesystem::path& outResolvedPath)
		{
			const std::filesystem::path packageJsonPath = packageDir / "package.json";
			if (!std::filesystem::exists(packageJsonPath)) return false;

			std::string content;
			if (!utils::file::tryReadFile(packageJsonPath, content)) return false;

			jw::Value val;
			try
			{
				val = jw::parse(content);
			}
			catch (const jw::parse_error&)
			{
				LOG_ERROR("Failed to parse package.json:", packageJsonPath.string());
				return false;
			}

			if (val.has_key("exports") && val["exports"].has_key(exportKey))
			{
				if (const auto target = getExportTargetString(val["exports"][exportKey]))
				{
					const auto candidatePath = (packageDir / *target).lexically_normal();
					if (std::filesystem::exists(candidatePath) && std::filesystem::is_regular_file(candidatePath))
					{
						outResolvedPath = candidatePath;
						return true;
					}
				}
			}

			if (exportKey == "." && val.has_key("main") && val["main"].is_string())
			{
				const auto candidatePath = (packageDir / val["main"].get<std::string>()).lexically_normal();
				if (std::filesystem::exists(candidatePath) && std::filesystem::is_regular_file(candidatePath))
				{
					outResolvedPath = candidatePath;
					return true;
				}
			}

			return false;
		}

		static bool resolveNodeModuleImport(
			const std::filesystem::path& nodeModulesPath, const std::string& import, std::filesystem::path& outResolvedPath)
		{
			const std::filesystem::path importPath = std::filesystem::path(import).lexically_normal();
			std::filesystem::path accumulated;
			std::filesystem::path packageDir;
			std::filesystem::path packageRootRel;

			for (const auto& segment : importPath)
			{
				accumulated /= segment;
				const std::filesystem::path packageJsonPath = nodeModulesPath / accumulated / "package.json";
				if (std::filesystem::exists(packageJsonPath))
				{
					packageDir = nodeModulesPath / accumulated;
					packageRootRel = accumulated;
				}
			}

			if (packageDir.empty()) return false;

			std::string exportKey = ".";
			if (packageRootRel != importPath)
			{
				const auto subpath = importPath.lexically_relative(packageRootRel);
				exportKey = "./" + subpath.generic_string();
			}

			return resolveFromPackageJson(packageDir, exportKey, outResolvedPath);
		}

		static bool moduleExistsInDirectory(const std::filesystem::path& dirPath, std::filesystem::path& foundPath)
		{
			if (!std::filesystem::exists(dirPath) || !std::filesystem::is_directory(dirPath)) return false;

			static constexpr std::array INDEX_FILES
				= {"index.ts", "index.tsx", "index.mts", "index.cts", "index.js", "index.jsx", "index.mjs", "index.cjs"};
			for (const auto* indexFile : INDEX_FILES)
			{
				const std::filesystem::path candidatePath = dirPath / indexFile;
				if (std::filesystem::exists(candidatePath))
				{
					foundPath = candidatePath;
					return true;
				}
			}

			// parse package.json to get the main or exports entry
			return resolveFromPackageJson(dirPath, ".", foundPath);
		}

		static std::filesystem::path findProjectRoot(const std::filesystem::path& startPath)
		{
			auto searchPath = startPath;
			for (;;)
			{
				if (std::filesystem::exists(searchPath / "node_modules") || std::filesystem::exists(searchPath / "package.json"))
					return searchPath;
				if (!searchPath.has_parent_path() || searchPath == searchPath.parent_path()) return startPath;
				searchPath = searchPath.parent_path();
			}
		}

		static bool isBuiltInModule(std::string_view import, std::string_view mod)
		{
			if (import == mod) return true;
			if (utils::str::bStartWith(import, mod) && import.size() > mod.size() && import[mod.size()] == '/') return true;

			const std::string nodeMod = std::string("node:") + std::string(mod);
			if (import == nodeMod) return true;
			return utils::str::bStartWith(import, nodeMod) && import.size() > nodeMod.size() && import[nodeMod.size()] == '/';
		}

		static bool isBuiltInStdImport(std::string_view import)
		{
			if (isBuiltInModule(import, "fs") || isBuiltInModule(import, "path")) return true;

			const auto lowerImport = utils::str::toLower(import);
			return lowerImport == "bun" || utils::str::bStartWith(lowerImport, "bun/")
				|| utils::str::bStartWith(lowerImport, "bun:") || utils::str::bStartWith(lowerImport, "node:");
		}

		static bool bNonStdModuleExistAux(
			const std::filesystem::path& parentPath, const std::string& import, std::filesystem::path& outResolvedPath)
		{
			std::filesystem::path path = (parentPath / import).lexically_normal();
			if (std::filesystem::exists(path) && std::filesystem::is_regular_file(path))
			{
				outResolvedPath = path;
				return true;
			}

			for (const auto* ext : TsLanguage::EXTENSION_LIST)
			{
				const std::filesystem::path candidatePath = std::filesystem::path(path.string() + ext).lexically_normal();
				if (std::filesystem::exists(candidatePath))
				{
					outResolvedPath = candidatePath;
					return true;
				}
			}

			if (std::filesystem::is_directory(path) && moduleExistsInDirectory(path, outResolvedPath)) return true;

			if (parentPath.filename() == "node_modules") return resolveNodeModuleImport(parentPath, import, outResolvedPath);

			return false;
		}
	} // namespace detail

	std::vector<std::string> TsLanguage::getAliasList() const { return {"ts", "js", "tsx", "jsx", "react"}; }

	bool TsLanguage::isCandidate(const std::filesystem::path& rootScanPath) const
	{
		namespace fs = std::filesystem;
		std::error_code ec;

		// scan root may be a single file
		if (fs::is_regular_file(rootScanPath, ec) && !ec) return isCandidate(rootScanPath.parent_path());

		static constexpr auto MARKER_LIST = {"node_modules", "tsconfig.json", "package.json"};
		static constexpr auto MAIN_LIST = {"index.ts", "index.tsx", "index.js", "main.ts", "main.tsx", "main.js"};

		// marker files and entry files at the scan root or in src/
		if (hasMarkerFile(rootScanPath, MARKER_LIST) || hasMarkerFile(rootScanPath, MAIN_LIST)
			|| hasMarkerFile(rootScanPath / "src", MAIN_LIST))
			return true;

		// browse source files: entry files anywhere, or a high TS/JS ratio among the first code files
		if (browseIsCandidate(rootScanPath, EXTENSION_LIST, MAIN_LIST)) return true;

		// parent directory: markers only, do not browse sibling projects
		const auto parentPath = rootScanPath.parent_path();
		if (parentPath.empty() || parentPath == rootScanPath) return false;
		return hasMarkerFile(parentPath, MARKER_LIST) || hasMarkerFile(parentPath, MAIN_LIST)
			|| hasMarkerFile(parentPath / "src", MAIN_LIST);
	}

	std::string TsLanguage::getMainAlias() const { return "ts"; }

	std::vector<std::filesystem::path> TsLanguage::getAdditionalResolutionIncludePathList(
		const std::filesystem::path& /* filePath */) const
	{
		return {};
	}

	std::string TsLanguage::getComment() const { return {}; }

	void TsLanguage::init(const std::filesystem::path& rootScanPath)
	{
		const auto projectPath = detail::findProjectRoot(rootScanPath);
		nodeModulesPath = projectPath / "node_modules";
		std::string content;
		const auto tsconfigPath = projectPath / "tsconfig.json";
		if (!utils::file::tryReadFile(tsconfigPath, content)) return;
		jw::Value val;
		try
		{
			val = jw::parse(content, jw::e_read_flag::allow_comments_and_trailing_commas);
		}
		catch (const jw::parse_error&)
		{
			LOG_ERROR("Failed to parse tsconfig.json:", tsconfigPath.string());
			return;
		}
		if (!val.has_key("compilerOptions")) return;
		const auto compilerOptions = val["compilerOptions"];
		if (!compilerOptions.has_key("paths")) return;
		std::map<std::string, std::vector<std::string>> relativePathListMap;
		try
		{
			relativePathListMap = compilerOptions.get<std::map<std::string, std::vector<std::string>>>("paths");
		}
		catch (const jw::error&)
		{
			LOG_ERROR("Failed to read tsconfig.json paths:", tsconfigPath.string());
			return;
		}
		for (const auto& [key, value] : relativePathListMap)
		{
			std::string_view keyView = key;
			utils::str::bEndWith(keyView, "*", &keyView);
			for (const auto& path : value)
			{
				std::string_view pathView = path;
				utils::str::bEndWith(pathView, "*", &pathView);
				const auto targetPath = (projectPath / pathView).lexically_normal();
				pathListMap[std::filesystem::path(keyView)].push_back(targetPath);
			}
		}
	}

	bool TsLanguage::isLanguageFile(const std::filesystem::path& filePath) const
	{
		if (!nodeModulesPath.empty())
		{
			std::error_code ec;
			const auto rel
				= std::filesystem::relative(std::filesystem::absolute(filePath), std::filesystem::absolute(nodeModulesPath), ec);
			if (!ec && !rel.empty() && !rel.generic_string().starts_with("..")) return false;
		}

		for (const auto& entry : TsLanguage::EXTENSION_LIST)
			if (filePath.extension() == entry) return true;
		return false;
	}

	std::vector<std::string> TsLanguage::getImportList(const std::filesystem::path& filePath) const
	{
		std::string content;
		if (!utils::file::tryReadFile(filePath, content))
		{
			LOG_ERROR("Failed to read file:", filePath.string());
			return {};
		}
		std::string_view contentView = content;
		return detail::getIncludeList(contentView);
	}

	bool TsLanguage::resolveImport(
		const std::filesystem::path& parentPath, const std::string& import, std::filesystem::path& outResolvedPath) const
	{
		if (detail::bNonStdModuleExistAux(parentPath, import, outResolvedPath)) return true;

		for (const auto& [alias, pathList] : pathListMap)
		{
			std::string_view substr;
			auto prefix = alias.string();
			if (utils::str::bStartWith(import, prefix, &substr))
			{
				for (const auto& p : pathList)
				{
					if (detail::bNonStdModuleExistAux(p, std::string(substr), outResolvedPath)) return true;
				}
			}
		}

		return false;
	}

	bool TsLanguage::resolveStdImport(const std::string& import, std::string& outResolvedImport) const
	{
		if (detail::isBuiltInStdImport(import))
		{
			outResolvedImport = import;
			return true;
		}

		std::filesystem::path resolvedPath;
		if (this->resolveImport(nodeModulesPath, import, resolvedPath))
		{
			outResolvedImport = import;
			return true;
		}
		return false;
	}

	std::filesystem::path TsLanguage::getReferencePath(const std::filesystem::path& filePath,
		const std::map<std::filesystem::path, std::vector<std::filesystem::path>>& /* importListMap */) const
	{
		static constexpr auto SPECIAL_EXTENSION_LIST = {".module.css"};

		// remove special extensions
		std::string filePathString = filePath.string();
		std::string_view goodFilePathView = filePathString;
		for (const auto& extension : SPECIAL_EXTENSION_LIST) utils::str::bEndWith(goodFilePathView, extension, &goodFilePathView);

		auto basePath = std::filesystem::path(goodFilePathView);

		for (const auto& extension : TsLanguage::EXTENSION_LIST)
			if (basePath.extension() == extension) return basePath.parent_path() / basePath.stem();
		return basePath;
	}

} // namespace languages::impl::ts
