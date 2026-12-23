#include "Paths.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <cctype>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;

namespace {

#ifdef _WIN32
std::string embeddedKeyFor(const fs::path& file) {
    std::error_code ec;
    const fs::path rel = fs::relative(file, Paths::executableDir(), ec);
    const std::string raw = (!ec && !rel.empty()) ? rel.lexically_normal().generic_string() : file.generic_string();
    std::string key;
    key.reserve(raw.size());
    for (unsigned char c : raw) {
        key.push_back(std::isalnum(c) ? static_cast<char>(std::toupper(c)) : '_');
    }
    return key;
}

bool readEmbeddedBytes(const fs::path& file, std::vector<unsigned char>& out) {
    const std::string key = embeddedKeyFor(file);
    HRSRC res = FindResourceA(nullptr, key.c_str(), MAKEINTRESOURCEA(10));
    if (!res) {
        return false;
    }
    HGLOBAL loaded = LoadResource(nullptr, res);
    if (!loaded) {
        return false;
    }
    const void* ptr = LockResource(loaded);
    const DWORD size = SizeofResource(nullptr, res);
    if (!ptr || size == 0) {
        return false;
    }
    const auto* bytes = static_cast<const unsigned char*>(ptr);
    out.assign(bytes, bytes + size);
    return true;
}

bool hasEmbeddedBytes(const fs::path& file) {
    const std::string key = embeddedKeyFor(file);
    return FindResourceA(nullptr, key.c_str(), MAKEINTRESOURCEA(10)) != nullptr;
}
#endif

}

namespace Paths {

const fs::path& executableDir() {
    static const fs::path dir = [] {
#ifdef _WIN32
        std::wstring buffer(MAX_PATH, L'\0');
        DWORD len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        while (len == buffer.size()) {
            buffer.resize(buffer.size() * 2);
            len = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        }
        buffer.resize(len);
        return fs::path(buffer).parent_path();
#else
        return fs::current_path();
#endif
    }();
    return dir;
}

fs::path resource(const std::string& relative) {
    return executableDir() / fs::u8path(relative);
}

std::string normalizeKey(const std::string& relative) {
    return fs::u8path(relative).lexically_normal().generic_string();
}

bool hasResource(const fs::path& file) {
    if (fs::exists(file)) {
        return true;
    }
#ifdef _WIN32
    return hasEmbeddedBytes(file);
#else
    return false;
#endif
}

bool readBinary(const fs::path& file, std::vector<unsigned char>& out) {
    std::ifstream stream(file, std::ios::binary);
    if (stream) {
        out.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
        return true;
    }
#ifdef _WIN32
    return readEmbeddedBytes(file, out);
#else
    return false;
#endif
}

bool readText(const fs::path& file, std::string& out) {
    std::ifstream stream(file, std::ios::binary);
    if (stream) {
        out.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
        return true;
    }
#ifdef _WIN32
    std::vector<unsigned char> bytes;
    if (readEmbeddedBytes(file, bytes)) {
        out.assign(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        return true;
    }
#endif
    return false;
}

}
