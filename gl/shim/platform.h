#ifndef BF_PLATFORM_H
#define BF_PLATFORM_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#define PLATFORM_LOCK_INIT SRWLOCK_INIT
#define LIBRARY_NAME(windows, linux, mac) windows
#define LIBRARY_FILE(windows, linux, mac) L"" windows
typedef SRWLOCK PlatformLock;
typedef wchar_t PathChar;

static inline int compare_names(const char *a, const char *b) { return _stricmp(a, b); }
static inline void lock_on(PlatformLock *lock) { AcquireSRWLockExclusive(lock); }
static inline void lock_off(PlatformLock *lock) { ReleaseSRWLockExclusive(lock); }

static inline void choose_folder(PathChar chosen[1024], const uint8_t *folder, size_t length) {
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)folder, (int)length, chosen, 1000);
    chosen[n > 0 ? n : 0] = 0;
}

static inline int find_folder(const PathChar *chosen, PathChar *folder, unsigned capacity) {
    if (chosen[0]) {
        wcscpy_s(folder, capacity, chosen);
        return 1;
    }
    DWORD n = GetModuleFileNameW(NULL, folder, capacity);
    if (!n || n >= capacity) return 0;
    wchar_t *end = wcsrchr(folder, L'\\');
    if (end) *end = 0;
    return end != NULL;
}

static inline void *open_library(const PathChar *folder, const PathChar *name) {
    wchar_t path[1200];
    if (swprintf(path, 1200, L"%ls\\%ls", folder, name) < 0) return NULL;
    return LoadLibraryExW(path, NULL, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
}

static inline void *symbol_of(void *library, const char *name) { return (void *)GetProcAddress(library, name); }
static inline unsigned long system_error(void) { return GetLastError(); }

static inline void tell_missing(char *message, size_t capacity, const char *needs, const PathChar *folder) {
    char place[2200] = "";
    DWORD code = GetLastError();
    WideCharToMultiByte(CP_UTF8, 0, folder, -1, place, sizeof place, NULL, NULL);
    snprintf(message, capacity, "%s beside the program, in `%.900s` (0x%lx)", needs, place, code);
}
#else
#include <dlfcn.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <strings.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#define LIBRARY_NAME(windows, linux, mac) mac
#else
#define LIBRARY_NAME(windows, linux, mac) linux
#endif

#define PLATFORM_LOCK_INIT PTHREAD_MUTEX_INITIALIZER
#define LIBRARY_FILE LIBRARY_NAME
typedef pthread_mutex_t PlatformLock;
typedef char PathChar;

static inline int compare_names(const char *a, const char *b) { return strcasecmp(a, b); }
static inline void lock_on(PlatformLock *lock) { pthread_mutex_lock(lock); }
static inline void lock_off(PlatformLock *lock) { pthread_mutex_unlock(lock); }

static inline void choose_folder(PathChar chosen[1024], const uint8_t *folder, size_t length) {
    size_t n = length < 1000 ? length : 0;
    memcpy(chosen, folder, n);
    chosen[n] = 0;
}

static inline int find_folder(const PathChar *chosen, PathChar *folder, unsigned capacity) {
    char own[PATH_MAX] = "", real[PATH_MAX];
    if (chosen[0]) return snprintf(folder, capacity, "%s", chosen) < (int)capacity;
#if defined(__APPLE__)
    uint32_t room = sizeof own;
    if (_NSGetExecutablePath(own, &room)) return 0;
#else
    if (readlink("/proc/self/exe", own, sizeof own - 1) <= 0) return 0;
#endif
    char *end = realpath(own, real) ? strrchr(real, '/') : NULL;
    if (!end) return 0;
    *end = 0;
    return snprintf(folder, capacity, "%s", real) < (int)capacity;
}

static inline void *open_library(const PathChar *folder, const PathChar *name) {
    char path[1200];
    if (snprintf(path, sizeof path, "%s/%s", folder, name) >= (int)sizeof path) return NULL;
    return dlopen(path, RTLD_NOW | RTLD_LOCAL);
}

static inline void *symbol_of(void *library, const char *name) { return dlsym(library, name); }
static inline unsigned long system_error(void) { return (unsigned long)errno; }

static inline void tell_missing(char *message, size_t capacity, const char *needs, const PathChar *folder) {
    const char *reason = dlerror();
    snprintf(message, capacity, "%s beside the program, in `%.900s` (%.300s)", needs, folder, reason ? reason : "the path is too long");
}

static inline void use_software_driver(const PathChar *folder) {
    char path[1200];
    if (snprintf(path, sizeof path, "%s/vk_swiftshader_icd.json", folder) >= (int)sizeof path || access(path, R_OK)) return;
#if !defined(__APPLE__)
    open_library(folder, "libvulkan.so.1");
#endif
    unsetenv("VK_DRIVER_FILES");
    setenv("VK_ICD_FILENAMES", path, 1);
}
#endif
#endif
