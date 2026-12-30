#include "mm6r/app/places.h"

#include "mm6r/platform/window.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <system_error>

namespace mm6r::app {

namespace {

// Where the game's folder the player chose is kept, among the files written.
constexpr const char* kGameFolderFile = "game-folder.txt";

// The entry of `dir` named `name` in any case (the game's folders differ:
// DATA, Data, data).
std::optional<std::filesystem::path> childNamed(const std::filesystem::path& dir, std::string_view name) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
        // Not string(): on Windows it throws for a name outside the code page.
        const auto found = entry.path().filename().u8string();
        if (found.size() == name.size() &&
            std::equal(found.begin(), found.end(), name.begin(), [](char8_t a, char b) {
                return std::tolower(static_cast<unsigned char>(a)) ==
                       std::tolower(static_cast<unsigned char>(b));
            })) {
            return entry.path();
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<OwnFiles> installedFiles(const std::filesystem::path& programDir,
                                       const std::filesystem::path& userDir) {
    for (const auto& share : {programDir / "share" / "mm6r", programDir / ".." / "share" / "mm6r"}) {
        std::error_code error;
        if (std::filesystem::is_regular_file(share / "rules" / "mm6.json", error)) {
            return OwnFiles{
                .rules = share / "rules", .ui = share / "ui", .lang = share / "lang", .written = userDir};
        }
    }
    return std::nullopt;
}

OwnFiles ownFilesFor(const std::filesystem::path& programDir, const std::filesystem::path& sourceTree) {
    const auto shipped = programDir / "mm6r";
    std::error_code error;
    if (std::filesystem::is_regular_file(shipped / "rules" / "mm6.json", error)) {
        return {
            .rules = shipped / "rules", .ui = shipped / "ui", .lang = shipped / "lang", .written = shipped};
    }
    return {.rules = sourceTree / "rules",
            .ui = sourceTree / "ui",
            .lang = sourceTree / "lang",
            .written = programDir};
}

std::optional<std::filesystem::path> sourceTreeAbove(const std::filesystem::path& programDir) {
    std::error_code error;
    for (auto dir = programDir; !dir.empty(); dir = dir.parent_path()) {
        if (std::filesystem::is_regular_file(dir / "rules" / "mm6.json", error)) {
            return dir;
        }
        if (dir == dir.parent_path()) {
            break;
        }
    }
    return std::nullopt;
}

const OwnFiles& ownFiles() {
    static const OwnFiles files = [] {
        const auto programDir = platform::programDirectory();
        // The user's folder is asked for (and made) only when it is needed.
        if (installedFiles(programDir, {})) {
            return *installedFiles(programDir, platform::userDirectory());
        }
        return ownFilesFor(programDir, sourceTreeAbove(programDir).value_or(programDir));
    }();
    return files;
}

bool holdsGame(const std::filesystem::path& dir) {
    const auto data = childNamed(dir, "data");
    return data && childNamed(*data, "icons.lod").has_value();
}

std::optional<std::filesystem::path> rememberedGame(const std::filesystem::path& written) {
    std::ifstream in(written / kGameFolderFile, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    const std::filesystem::path dir(std::u8string(text.begin(), text.end()));
    return !dir.empty() && holdsGame(dir) ? std::optional(dir) : std::nullopt;
}

bool rememberGame(const std::filesystem::path& written, const std::filesystem::path& game) {
    std::error_code error;
    std::filesystem::create_directories(written, error);
    std::ofstream out(written / kGameFolderFile, std::ios::binary);
    const auto text = game.u8string();
    out << std::string(text.begin(), text.end());
    out.close();
    return out.good();
}

bool canWriteInto(const std::filesystem::path& dir) {
    const auto probe = dir / "mm6r-write-probe.tmp";
    bool made = false;
    {
        std::ofstream out(probe, std::ios::binary | std::ios::trunc);
        out << "mm6r";
        out.close();
        made = !out.fail();
    }
    std::error_code ignored;
    std::filesystem::remove(probe, ignored);
    return made;
}

std::filesystem::path localAppData() {
#if defined(_WIN32)
    wchar_t* buffer = nullptr;
    std::size_t length = 0;
    std::filesystem::path found;
    if (_wdupenv_s(&buffer, &length, L"LOCALAPPDATA") == 0 && buffer != nullptr) {
        found = buffer;
    }
    std::free(buffer);
    return found;
#else
    return {};
#endif
}

std::filesystem::path virtualStoreFor(const std::filesystem::path& dir,
                                      const std::filesystem::path& localAppData) {
    return localAppData / "VirtualStore" / dir.relative_path();
}

std::filesystem::path fileNamed(const std::filesystem::path& dir, const std::filesystem::path& name) {
    auto exact = dir / name;
    std::error_code error;
    if (std::filesystem::exists(exact, error)) {
        return exact;
    }
    return childNamed(dir, name.string()).value_or(std::move(exact));
}

std::filesystem::path SharedFolder::read(const std::filesystem::path& name) const {
    std::error_code error;
    auto own = fileNamed(written, name);
    if (!under || std::filesystem::exists(own, error)) {
        return own;
    }
    const auto below = fileNamed(*under, name);
    return std::filesystem::exists(below, error) ? below : own;
}

std::filesystem::path SharedFolder::write(const std::filesystem::path& name) const {
    return fileNamed(written, name);
}

SharedFolder sharedFolder(const std::filesystem::path& dir, bool writable,
                          const std::filesystem::path& localAppData) {
    if (writable || localAppData.empty()) {
        return {.written = dir, .under = std::nullopt};
    }
    return {.written = virtualStoreFor(dir, localAppData), .under = dir};
}

std::filesystem::path ownWrittenFolder(const std::filesystem::path& preferred, bool writable,
                                       const std::filesystem::path& localAppData) {
    if (writable) {
        return preferred;
    }
    return localAppData.empty() ? std::filesystem::path() : localAppData / "mm6r";
}

std::filesystem::path settingsFile(const std::filesystem::path& programDir, const OwnFiles& own) {
    if (holdsGame(programDir)) {
        return childNamed(programDir, "mm6.ini").value_or(programDir / "mm6.ini");
    }
    return own.written / "mm6r.ini";
}

std::optional<std::filesystem::path> gameFolder(const std::optional<std::filesystem::path>& argument,
                                                const std::optional<std::filesystem::path>& variable,
                                                const std::filesystem::path& programDir) {
    // Without a separator at the end (C:/Games/MM6/ as C:/Games/MM6).
    const auto bare = [](const std::filesystem::path& dir) {
        return dir.has_filename() || dir == dir.root_path() ? dir : dir.parent_path();
    };
    if (argument) {
        return bare(*argument);
    }
    if (variable) {
        return bare(*variable);
    }
    if (holdsGame(programDir)) {
        return programDir;
    }
    return std::nullopt;
}

} // namespace mm6r::app
