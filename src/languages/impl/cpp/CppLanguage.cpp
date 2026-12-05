#include "CppLanguage.hpp"
#include "languages/detection.hpp"
#include "utils/container.hpp"
#include "utils/file.hpp"
#include "utils/str.hpp"
#include "yyjsonWrap/yyjsonWrap.hpp"
#include <array>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdio.h> // NOLINT -- need for popen and pclose
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#ifdef _WIN32
#define popen  _popen  // NOLINT -- need for popen and pclose
#define pclose _pclose // NOLINT -- need for popen and pclose
#endif

// one compile_commands.json entry
struct CompileCommandEntry
{
	std::string directory;
	std::string command;
	std::vector<std::string> arguments;
	std::string file;
};

template <> CompileCommandEntry fromJson(const ValueWrapper& value)
{
	CompileCommandEntry entry;
	if (value.hasKey("directory")) entry.directory = static_cast<std::string>(value["directory"]);
	if (value.hasKey("command")) entry.command = static_cast<std::string>(value["command"]);
	if (value.hasKey("arguments")) entry.arguments = static_cast<std::vector<std::string>>(value["arguments"]);
	if (value.hasKey("file")) entry.file = static_cast<std::string>(value["file"]);
	return entry;
}

namespace languages::impl::cpp
{
	namespace detail
	{

		static std::string_view parseIncludePath(std::string_view line)
		{
			// skip non-#include lines
			if (!utils::str::bStartWith(utils::str::trim(line), "#include", &line)) return {};
			line = utils::str::trim(line);
			if (line.size() < 2) return {};
			const char open = line.front();
			const char close = line.back();
			// accept "path" or <path> forms only
			if ((open == '"' && close == '"') || (open == '<' && close == '>')) return line.substr(1, line.size() - 2);
			return {};
		}

		static std::vector<std::string> getIncludeList(std::string_view contentView)
		{
			std::vector<std::string> includeList;

			static const std::vector<utils::str::Delimiter> COMMENT_DELIMITER_LIST{
				{.start = "//", .end = "\n"},
				{.start = "/*", .end = "*/"},
			};

			// strip comments, then scan each line for #include directives
			for (const auto segment : utils::str::stripDelimiters(contentView, COMMENT_DELIMITER_LIST))
				for (const auto line : utils::str::split(segment, '\n'))
				{
					const auto path = parseIncludePath(line);
					if (!path.empty()) includeList.emplace_back(path);
				}

			return includeList;
		}
	} // namespace detail

	std::vector<std::string> CppLanguage::getAliasList() const { return {"cpp", "c++"}; }

	bool CppLanguage::isCandidate(const std::filesystem::path& rootScanPath) const
	{
		namespace fs = std::filesystem;
		std::error_code ec;

		// scan root may be a single file (e.g. src/main.cpp)
		if (fs::is_regular_file(rootScanPath, ec) && !ec) return isCandidate(rootScanPath.parent_path());

		static constexpr auto MARKER_LIST
			= {"CMakeLists.txt", "compile_flags.txt", "compile_commands.json", "meson.build", "Makefile.am", "configure.ac"};
		static constexpr auto MAIN_LIST = {"main.c", "main.cpp"};

		// marker files and main.c/main.cpp at the scan root or in src/
		if (hasMarkerFile(rootScanPath, MARKER_LIST) || hasMarkerFile(rootScanPath, MAIN_LIST)
			|| hasMarkerFile(rootScanPath / "src", MAIN_LIST))
			return true;

		// browse source files: main.c/main.cpp anywhere, or a high C++ ratio among the first code files
		if (browseIsCandidate(rootScanPath, EXTENSION_LIST, MAIN_LIST)) return true;

		// parent directory: markers only, do not browse sibling projects
		const auto parentPath = rootScanPath.parent_path();
		if (parentPath.empty() || parentPath == rootScanPath) return false;
		return hasMarkerFile(parentPath, MARKER_LIST) || hasMarkerFile(parentPath, MAIN_LIST)
			|| hasMarkerFile(parentPath / "src", MAIN_LIST);
	}

	std::string CppLanguage::getMainAlias() const { return "cpp"; }

	std::filesystem::path CppLanguage::findCompileCommandsPath(const std::filesystem::path& rootScanPath)
	{
		namespace fs = std::filesystem;
		const fs::path root = fs::absolute(rootScanPath);
		std::vector<fs::path> candidateList = {root / "compile_commands.json", root / "build" / "compile_commands.json"};
		const auto parentPath = root.parent_path();
		// parent of the scan root, but not when root is already a filesystem root
		if (!parentPath.empty() && parentPath != root)
		{
			candidateList.push_back(parentPath / "compile_commands.json");
			candidateList.push_back(parentPath / "build" / "compile_commands.json");
		}
		std::error_code ec;
		for (const auto& candidate : candidateList)
			if (fs::is_regular_file(candidate, ec) && !ec) return candidate;
		return {};
	}

	void CppLanguage::loadCompileCommands(const std::filesystem::path& rootScanPath)
	{
		namespace fs = std::filesystem;
		const auto foundCompileCommandsPath = findCompileCommandsPath(rootScanPath);
		if (foundCompileCommandsPath.empty()) return;

		std::string content;
		if (!utils::file::tryReadFile(foundCompileCommandsPath, content))
		{
			LOG_ERROR("Failed to read compile_commands.json:", foundCompileCommandsPath.string());
			return;
		}
		DocWrapper doc(content);
		if (doc.doc == nullptr)
		{
			LOG_ERROR("Failed to parse compile_commands.json:", foundCompileCommandsPath.string());
			return;
		}

		ValueWrapper root = doc;
		// compilation database is a JSON array of command objects
		if (root.val_ == nullptr || !yyjson_is_arr(root.val_))
		{
			LOG_ERROR("compile_commands.json is not an array:", foundCompileCommandsPath.string());
			return;
		}
		// split a command on whitespace; double quotes group a token; backslashes stay literal
		auto splitCommand = [](std::string_view command)
		{
			std::vector<std::string> tokenList;
			std::string current;
			bool bInQuote = false;
			for (const char c : command)
			{
				if (c == '"')
				{
					bInQuote = !bInQuote;
					continue;
				}
				if (!bInQuote && (c == ' ' || c == '\t' || c == '\n' || c == '\r'))
				{
					if (!current.empty())
					{
						tokenList.push_back(current);
						current.clear();
					}
					continue;
				}
				current.push_back(c);
			}
			if (!current.empty()) tokenList.push_back(current);
			return tokenList;
		};

		const std::vector<CompileCommandEntry> entryList = root;
		for (const auto& entry : entryList)
		{
			if (entry.file.empty()) continue;
			const fs::path directory = entry.directory.empty() ? fs::current_path() : fs::path(entry.directory);
			fs::path filePath(entry.file);
			// a relative file is relative to the entry directory
			if (!filePath.is_absolute()) filePath = directory / filePath;
			filePath = fs::absolute(filePath).lexically_normal();
			if (additionalResolutionIncludePathListMap.contains(filePath)) continue;

			// prefer arguments; otherwise split the shell command
			const auto argList = entry.arguments.empty() ? splitCommand(entry.command) : entry.arguments;

			std::vector<fs::path> includePathList;
			for (size_t argIndex = 0; argIndex < argList.size(); ++argIndex)
			{
				const auto& arg = argList[argIndex];
				std::string include;
				if (arg == "-I")
				{
					if (argIndex + 1 >= argList.size()) continue;
					include = argList[++argIndex];
				}
				else if (arg.starts_with("-I") && arg.size() > 2)
					include = arg.substr(2);
				else
					continue;
				if (include.empty()) continue;
				fs::path includePath(include);
				// a relative -I path is relative to the entry directory
				if (!includePath.is_absolute()) includePath = directory / includePath;
				includePathList.push_back(fs::absolute(includePath).lexically_normal());
			}
			additionalResolutionIncludePathListMap.emplace(filePath, std::move(includePathList));
		}
		this->compileCommandsPath = fs::absolute(foundCompileCommandsPath).lexically_normal();
		LOG_INFO("compile_commands.json:", this->compileCommandsPath.string());
	}

	std::vector<std::filesystem::path> CppLanguage::getAdditionalResolutionIncludePathList(
		const std::filesystem::path& filePath) const
	{
		const auto key = std::filesystem::absolute(filePath).lexically_normal();
		const auto it = additionalResolutionIncludePathListMap.find(key);
		if (it == additionalResolutionIncludePathListMap.end()) return {};
		return it->second;
	}

	std::string CppLanguage::getComment() const
	{
		if (compileCommandsPath.empty()) return {};
		return compileCommandsPath.generic_string() + " used";
	}

	void CppLanguage::init(const std::filesystem::path& rootScanPath)
	{
		// per-file -I from compile_commands.json, independent of the compiler query below
		loadCompileCommands(rootScanPath);
		// retrieve all folders where standard-library headers should be found (g++)
		namespace fs = std::filesystem;

		const std::string compiler = "g++";

		const fs::path tmp = fs::temp_directory_path() / "print_compiler_path.tmp";
		{
			std::ofstream f(tmp);
			f << '\n';
		}
		const std::string cmd = compiler + " -E -x c++ \"" + tmp.string() + "\" -v 2>&1";
		FILE* pipe = popen(cmd.c_str(), "r"); // NOLINT -- need shell for 2>&1
		fs::remove(tmp);

		if (pipe == nullptr)
		{
			std::cerr << "Failed to run: " << compiler << "\n";
			return;
		}

		std::ostringstream raw;
		static constexpr size_t BUF_SIZE = 256;
		std::array<char, BUF_SIZE> buf{};
		while (fgets(buf.data(), static_cast<int>(buf.size()), pipe) != nullptr) raw << buf.data();
		pclose(pipe);

		const std::string out = raw.str();
		const std::string startMarker = "#include <...> search starts here:";
		const std::string endMarker = "End of search list.";

		auto startPos = out.find(startMarker);
		if (startPos == std::string::npos)
		{
			std::cerr << "Could not find include search list in compiler output.\n";
			return;
		}

		startPos += startMarker.size();
		auto endPos = out.find(endMarker, startPos);
		if (endPos == std::string::npos) endPos = out.size();

		const std::string block = out.substr(startPos, endPos - startPos);
		std::istringstream iss(block);
		std::string line;

		while (std::getline(iss, line))
		{
			size_t i = 0;
			while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
			if (i < line.size())
			{
				const std::string path = line.substr(i);
				if (!path.empty()) stdModulePathList.push_back(fs::path(path).lexically_normal().string());
			}
		}
		// stdModulePathList now holds those search directories
	}

	bool CppLanguage::isLanguageFile(const std::filesystem::path& filePath) const
	{
		for (const auto& entry : CppLanguage::EXTENSION_LIST)
			if (filePath.extension() == entry) return true;
		return false;
	}

	std::vector<std::string> CppLanguage::getImportList(const std::filesystem::path& filePath) const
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

	bool CppLanguage::resolveImport(
		const std::filesystem::path& parentPath, const std::string& import, std::filesystem::path& outResolvedPath) const
	{
		auto importPath = (parentPath / import).lexically_normal();
		if (!std::filesystem::exists(importPath)) return false;
		outResolvedPath = importPath;
		return true;
	}

	bool CppLanguage::resolveStdImport(const std::string& import, std::string& outResolvedImport) const
	{
		std::filesystem::path resolvedPath;
		for (const auto& stdModulePath : stdModulePathList)
		{
			// search each system include directory for the header
			if (this->resolveImport(stdModulePath, import, resolvedPath))
			{
				outResolvedImport = import;
				return true;
			}
		}
		return false;
	}

	std::filesystem::path CppLanguage::getReferencePath(const std::filesystem::path& filePath,
		const std::map<std::filesystem::path, std::vector<std::filesystem::path>>& importListMap) const
	{
		static constexpr auto HEADER_EXTENSION_LIST = {".h", ".hpp", ".h", ".hh", ".hxx"};
		auto basePath = filePath.parent_path() / filePath.stem();
		// header file: reference path is parent/filename-without-extension (e.g. include/myFile.hpp -> include/myFile)
		if (utils::container::contains(HEADER_EXTENSION_LIST, filePath.extension().string())) return basePath;
		auto it = importListMap.find(filePath);
		if (it == importListMap.end()) return basePath;
		for (const auto& import : it->second)
		{
			auto importPath = std::filesystem::path(import);
			// pair source file with a same-stem header import
			if (importPath.stem() == basePath.stem())
			{
				LOG_DEBUG(filePath.string(), "referenced with", importPath.string());
				return importPath.parent_path() / importPath.stem();
			}
		}
		return basePath;
	}

} // namespace languages::impl::cpp
