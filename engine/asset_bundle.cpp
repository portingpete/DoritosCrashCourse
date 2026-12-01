#include "asset_bundle.h"
#include <array>
#include <stdexcept>
#include <string>
#include <windows.h>

namespace Doritos::Engine {
void localPath(const std::filesystem::path& path) {
    for(auto cursor=std::filesystem::absolute(path);!cursor.empty();) {
        DWORD flags=GetFileAttributesW(cursor.c_str());
        if(flags!=INVALID_FILE_ATTRIBUTES && (flags&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("Native engine refuses linked asset/output paths");
        auto parent=cursor.parent_path(); if(parent==cursor)break; cursor=parent;
    }
}

std::filesystem::path assetDirectory(const std::filesystem::path& root) {
    const auto marker=root/"active-bundle.txt";
    localPath(marker);
    const auto flags=GetFileAttributesW(marker.c_str());
    if(flags==INVALID_FILE_ATTRIBUTES) {
        const auto error=GetLastError();
        if(error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND)return root;
        throw std::runtime_error("Cannot inspect the native asset bundle marker");
    }
    // Keep the opened generation readable while permitting atomic publication of the next one.
    const auto handle=CreateFileW(marker.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                                  nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(handle==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot open the native asset bundle marker");
    std::array<char,72> buffer{}; // Read one byte beyond "bundle-" and its SHA-256.
    DWORD bytes=0;
    const auto read=ReadFile(handle,buffer.data(),static_cast<DWORD>(buffer.size()),&bytes,nullptr);
    CloseHandle(handle);
    const std::string name(buffer.data(),bytes);
    if(!read||name.size()!=71||!name.starts_with("bundle-")||name.find_first_not_of("0123456789abcdef",7)!=std::string::npos)
        throw std::runtime_error("Invalid native asset bundle marker");
    const auto directory=root/name;
    const auto attributes=GetFileAttributesW(directory.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY)||(attributes&FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Native asset bundle directory missing or linked");
    return directory;
}
}
