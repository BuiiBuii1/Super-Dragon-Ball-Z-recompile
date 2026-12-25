#pragma once
// Not Microsoft's file: runtime/src/rollback_steam.cpp needs four calls of Windows to load Steam's library.
// On Linux these are the same calls for libsteam_api.so, which lies next to the game program (or its lib folder).
#include <dlfcn.h>
#include <unistd.h>
#include <cstdlib>
#include <string>

using HMODULE = void *;

inline int SetEnvironmentVariableA(const char *name, const char *value) { return setenv(name, value, 1) == 0; }
inline HMODULE LoadLibraryA(const char *) {
    char at[4096];
    const ssize_t n = readlink("/proc/self/exe", at, sizeof at - 1);
    std::string dir(at, n > 0 ? static_cast<std::size_t>(n) : 0);
    dir.resize(dir.find_last_of('/') == std::string::npos ? 0 : dir.find_last_of('/') + 1);
    return dlopen((dir + "libsteam_api.so").c_str(), RTLD_NOW | RTLD_LOCAL);
}
inline void *GetProcAddress(HMODULE lib, const char *name) { return dlsym(lib, name); }
