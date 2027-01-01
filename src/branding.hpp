#pragma once
#include <windows.h>
#include <cwchar>

namespace branding {
inline bool path(wchar_t (&out)[MAX_PATH], const wchar_t* root, const wchar_t* name) {
    return swprintf(out, MAX_PATH, L"%ls%ls", root, name) >= 0;
}

// A manual upgrade must not initialize two ASIs against the same game.
inline bool legacyPresent(const wchar_t* root) {
    wchar_t old[MAX_PATH];
    return !path(old, root, L"Shrek2Widescreen.asi") ||
           GetFileAttributesW(old) != INVALID_FILE_ATTRIBUTES ||
           GetModuleHandleW(L"Shrek2Widescreen.asi") != nullptr;
}

// Move the previous name only when the replacement does not already exist.
// Never overwrite a user's newer settings, history or log.
inline bool migrate(const wchar_t* root, const wchar_t* oldName, const wchar_t* newName) {
    wchar_t old[MAX_PATH], current[MAX_PATH];
    if (!path(old, root, oldName) || !path(current, root, newName)) return false;
    auto existing = GetFileAttributesW(current);
    if (existing != INVALID_FILE_ATTRIBUTES) return !(existing & FILE_ATTRIBUTE_DIRECTORY);
    auto previous = GetFileAttributesW(old);
    if (previous == INVALID_FILE_ATTRIBUTES) {
        auto error = GetLastError();
        return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
    }
    if (previous & FILE_ATTRIBUTE_DIRECTORY) return false;
    return MoveFileExW(old, current, MOVEFILE_WRITE_THROUGH) != 0;
}
}
