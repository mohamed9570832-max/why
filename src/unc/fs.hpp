#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace FS {

std::filesystem::path Workspace();
std::optional<std::filesystem::path> Resolve(const std::string& user_path);
std::optional<std::string> Read(const std::string& user_path);
bool Write(const std::string& user_path, const std::string& content);
bool Append(const std::string& user_path, const std::string& content);
bool Exists(const std::string& user_path);
bool Delete(const std::string& user_path);
std::vector<std::string> List(const std::string& user_dir);
bool MakeFolder(const std::string& user_path);
bool DelFolder(const std::string& user_path);

}  // namespace FS
