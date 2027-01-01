#include "branding.hpp"
#include <cassert>
#include <cstdio>
#include <string>

int main() {
    wchar_t temp[MAX_PATH], folder[MAX_PATH], root[MAX_PATH], file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH, temp));
    assert(GetTempFileNameW(temp, L"s2t", 0, folder));
    assert(DeleteFileW(folder) && CreateDirectoryW(folder, nullptr));
    assert(swprintf(root, MAX_PATH, L"%ls\\", folder) > 0);
    auto write = [&](const wchar_t* name, const char* text) {
        assert(branding::path(file, root, name));
        FILE* f = _wfopen(file, L"wb"); assert(f);
        assert(fputs(text, f) >= 0 && fclose(f) == 0);
    };
    auto read = [&](const wchar_t* name) {
        assert(branding::path(file, root, name));
        FILE* f = _wfopen(file, L"rb"); assert(f);
        char b[64]{};
        size_t n = fread(b, 1, sizeof(b), f); fclose(f);
        return std::string(b, n);
    };
    auto exists = [&](const wchar_t* name) {
        assert(branding::path(file, root, name));
        return GetFileAttributesW(file) != INVALID_FILE_ATTRIBUTES;
    };
    assert(!branding::legacyPresent(root));
    write(L"Shrek2Widescreen.asi", "legacy");
    assert(branding::legacyPresent(root));
    assert(branding::path(file,root,L"Shrek2Widescreen.asi") && DeleteFileW(file));
    assert(!branding::legacyPresent(root));
    assert(branding::migrate(root,L"missing.ini",L"new.ini"));
    write(L"Shrek2Widescreen.ini","settings");
    assert(branding::migrate(root,L"Shrek2Widescreen.ini",L"Shrek2Tweaks.ini"));
    assert(!exists(L"Shrek2Widescreen.ini") && read(L"Shrek2Tweaks.ini")=="settings");
    write(L"Shrek2Widescreen.ini","old");
    assert(branding::migrate(root,L"Shrek2Widescreen.ini",L"Shrek2Tweaks.ini"));
    assert(read(L"Shrek2Tweaks.ini")=="settings" && read(L"Shrek2Widescreen.ini")=="old");
    write(L"Shrek2Widescreen.history","commands");
    assert(branding::migrate(root,L"Shrek2Widescreen.history",L"Shrek2Tweaks.history"));
    assert(read(L"Shrek2Tweaks.history")=="commands");
    write(L"Shrek2Widescreen.log","prior logs");
    assert(branding::migrate(root,L"Shrek2Widescreen.log",L"Shrek2Tweaks.log"));
    assert(read(L"Shrek2Tweaks.log")=="prior logs");
    for(auto name:{L"Shrek2Widescreen.ini",L"Shrek2Tweaks.ini",L"Shrek2Tweaks.history",L"Shrek2Tweaks.log"}) {
        assert(branding::path(file,root,name)); assert(DeleteFileW(file));
    }
    assert(RemoveDirectoryW(folder));
    puts("BRANDING_MIGRATION_OK");
}
