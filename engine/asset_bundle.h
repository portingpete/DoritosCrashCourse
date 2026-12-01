#pragma once
#include <filesystem>

namespace Doritos::Engine {
void localPath(const std::filesystem::path& path);
std::filesystem::path assetDirectory(const std::filesystem::path& root);
}
