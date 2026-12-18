#include "unc/fs.hpp"
#include "core/console.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace FS {

namespace {

bool EnsureDir(const std::filesystem::path& p) {
    std::error_code ec;
    std::filesystem::create_directories(p, ec);
    return !ec;
}

}  // namespace

std::filesystem::path Workspace() {
    wchar_t* appdata = nullptr;
    size_t len = 0;
    _wdupenv_s(&appdata, &len, L"APPDATA");
    std::filesystem::path root;
    if (appdata) {
        root = std::filesystem::path(appdata) / "RobRush" / "workspace";
        free(appdata);
    } else {
        root = std::filesystem::temp_directory_path() / "RobRush" / "workspace";
    }
    EnsureDir(root);
    return root;
}

std::optional<std::filesystem::path> Resolve(const std::string& user_path) {
    auto root = Workspace();
    std::error_code ec;
    auto canonical_root = std::filesystem::weakly_canonical(root, ec);
    if (ec) canonical_root = root;

    auto combined = root / user_path;
    auto canonical = std::filesystem::weakly_canonical(combined, ec);
    if (ec) return std::nullopt;

    auto root_str = canonical_root.string();
    auto cand_str = canonical.string();
    if (cand_str.size() < root_str.size()) return std::nullopt;
    if (cand_str.compare(0, root_str.size(), root_str) != 0) return std::nullopt;

    return canonical;
}

std::optional<std::string> Read(const std::string& user_path) {
    auto p = Resolve(user_path);
    if (!p) {
        Console::Warn("readfile: path escapes workspace: " + user_path);
        return std::nullopt;
    }
    std::ifstream f(*p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

bool Write(const std::string& user_path, const std::string& content) {
    auto p = Resolve(user_path);
    if (!p) {
        Console::Warn("writefile: path escapes workspace: " + user_path);
        return false;
    }
    EnsureDir(p->parent_path());
    std::ofstream f(*p, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
    return f.good();
}

bool Append(const std::string& user_path, const std::string& content) {
    auto p = Resolve(user_path);
    if (!p) return false;
    EnsureDir(p->parent_path());
    std::ofstream f(*p, std::ios::binary | std::ios::app);
    if (!f) return false;
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
    return f.good();
}

bool Exists(const std::string& user_path) {
    auto p = Resolve(user_path);
    if (!p) return false;
    std::error_code ec;
    return std::filesystem::exists(*p, ec);
}

bool Delete(const std::string& user_path) {
    auto p = Resolve(user_path);
    if (!p) return false;
    std::error_code ec;
    return std::filesystem::remove(*p, ec);
}

std::vector<std::string> List(const std::string& user_dir) {
    std::vector<std::string> result;
    auto dir = user_dir.empty() ? Workspace() : Resolve(user_dir).value_or(Workspace());
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec) break;
        auto rel = std::filesystem::relative(entry.path(), Workspace(), ec);
        if (ec) continue;
        result.push_back(rel.generic_string());
    }
    return result;
}

bool MakeFolder(const std::string& user_path) {
    auto p = Resolve(user_path);
    if (!p) return false;
    return EnsureDir(*p);
}

bool DelFolder(const std::string& user_path) {
    auto p = Resolve(user_path);
    if (!p) return false;
    std::error_code ec;
    std::filesystem::remove_all(*p, ec);
    return !ec;
}

}  // namespace FS
