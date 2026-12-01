#include "asset_bundle.h"
#include <fstream>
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
    std::string name(71,'\0'); // "bundle-" followed by its SHA-256.
    std::ifstream stream(marker,std::ios::binary);
    if(!stream.read(name.data(),name.size())||stream.peek()!=std::char_traits<char>::eof()||
       !name.starts_with("bundle-")||name.find_first_not_of("0123456789abcdef",7)!=std::string::npos)
        throw std::runtime_error("Invalid native asset bundle marker");
    const auto directory=root/name;
    const auto attributes=GetFileAttributesW(directory.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES||!(attributes&FILE_ATTRIBUTE_DIRECTORY)||(attributes&FILE_ATTRIBUTE_REPARSE_POINT))
        throw std::runtime_error("Native asset bundle directory missing or linked");
    return directory;
}
}
