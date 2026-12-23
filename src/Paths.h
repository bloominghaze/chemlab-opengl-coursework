#pragma once
#include <filesystem>
#include <string>
#include <vector>

// Пошук ресурсів відносно каталогу виконуваного файлу та зчитування файлів.
namespace Paths {

const std::filesystem::path& executableDir();
std::filesystem::path resource(const std::string& relative);
std::string normalizeKey(const std::string& relative);
bool hasResource(const std::filesystem::path& file);
bool readBinary(const std::filesystem::path& file, std::vector<unsigned char>& out);
bool readText(const std::filesystem::path& file, std::string& out);

}
