#include "compiled.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <d3dcommon.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BUCKETS = 512, MOST_BYTES = 64 * 1024 * 1024, MOST_STORED = 256 * 1024 * 1024, PATH_ROOM = 1200 };

typedef HRESULT(WINAPI *Compile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob **, ID3DBlob **);
typedef HRESULT(WINAPI *CreateBlob)(SIZE_T, ID3DBlob **);
typedef struct Head { char magic[8]; uint64_t compiler, check; uint32_t key, code; } Head;
typedef struct Known { struct Known *next; uint64_t hash; size_t key, code; uint8_t data[]; } Known;

static SRWLOCK lock = SRWLOCK_INIT;
static Compile compile;
static CreateBlob create_blob;
static Known *known[BUCKETS];
static size_t known_bytes;
static wchar_t store[PATH_ROOM];
static uint64_t compiler;
static volatile LONG64 stored_bytes;

static uint64_t hash_of(const uint8_t *data, size_t size) {
    uint64_t h = 14695981039346656037ull;
    for (size_t i = 0; i < size; i++) h = (h ^ data[i]) * 1099511628211ull;
    return h ^ h >> 29;
}

static void forget_all(void) {
    for (int i = 0; i < BUCKETS; i++)
        while (known[i]) {
            Known *k = known[i];
            known[i] = k->next;
            free(k);
        }
    known_bytes = 0;
}

static uint8_t *key_of(LPCVOID source, SIZE_T size, LPCSTR entry, LPCSTR target, UINT first, UINT second, size_t *length) {
    size_t entry_size = strlen(entry) + 1, target_size = strlen(target) + 1;
    *length = sizeof first + sizeof second + entry_size + target_size + size;
    uint8_t *key = malloc(*length), *at = key;
    if (!key) return NULL;
    memcpy(at, &first, sizeof first);
    memcpy(at += sizeof first, &second, sizeof second);
    memcpy(at += sizeof second, entry, entry_size);
    memcpy(at += entry_size, target, target_size);
    memcpy(at + target_size, source, size);
    return key;
}

static int find(const uint8_t *key, size_t length, uint64_t hash, ID3DBlob **code) {
    int found = 0;
    AcquireSRWLockShared(&lock);
    for (Known *k = known[hash % BUCKETS]; k && !found; k = k->next) {
        if (k->hash != hash || k->key != length || memcmp(k->data, key, length) || FAILED(create_blob(k->code, code))) continue;
        memcpy(ID3D10Blob_GetBufferPointer(*code), k->data + length, k->code);
        found = 1;
    }
    ReleaseSRWLockShared(&lock);
    return found;
}

static void keep(const uint8_t *key, size_t length, uint64_t hash, ID3DBlob *code) {
    size_t size = ID3D10Blob_GetBufferSize(code);
    Known *k = length + size < MOST_BYTES / 4 ? malloc(sizeof *k + length + size) : NULL;
    if (!k) return;
    k->hash = hash;
    k->key = length;
    k->code = size;
    memcpy(k->data, key, length);
    memcpy(k->data + length, ID3D10Blob_GetBufferPointer(code), size);
    AcquireSRWLockExclusive(&lock);
    if (known_bytes + length + size > MOST_BYTES) forget_all();
    known_bytes += length + size;
    k->next = known[hash % BUCKETS];
    known[hash % BUCKETS] = k;
    ReleaseSRWLockExclusive(&lock);
}

static const char MAGIC[8] = "bfdxbc1";

static uint64_t compiler_of(HMODULE module) {
    const uint8_t *base = (const uint8_t *)module;
    const IMAGE_NT_HEADERS *head = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    return (uint64_t)head->FileHeader.TimeDateStamp << 32 ^ (uint64_t)head->OptionalHeader.CheckSum << 8 ^ head->OptionalHeader.SizeOfImage;
}

static LONG64 weigh_store(int empty) {
    wchar_t path[PATH_ROOM + 64];
    WIN32_FIND_DATAW each;
    LONG64 total = 0;
    swprintf(path, PATH_ROOM + 64, L"%ls\\*.dxbc*", store);
    HANDLE list = FindFirstFileW(path, &each);
    if (list == INVALID_HANDLE_VALUE) return 0;
    do {
        if (each.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (empty && swprintf(path, PATH_ROOM + 64, L"%ls\\%ls", store, each.cFileName) > 0 && DeleteFileW(path)) continue;
        total += (LONG64)each.nFileSizeHigh << 32 | each.nFileSizeLow;
    } while (FindNextFileW(list, &each));
    FindClose(list);
    return total;
}

static void open_store(HMODULE module) {
    wchar_t base[PATH_ROOM - 64];
    DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", base, PATH_ROOM - 64);
    if (store[0] || !size || size >= PATH_ROOM - 64) return;
    compiler = compiler_of(module);
    swprintf(store, PATH_ROOM, L"%ls\\bloodframes", base);
    CreateDirectoryW(store, NULL);
    swprintf(store, PATH_ROOM, L"%ls\\bloodframes\\shaders", base);
    if (!CreateDirectoryW(store, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) {
        store[0] = 0;
        return;
    }
    LONG64 total = weigh_store(0);
    stored_bytes = total > MOST_STORED / 4 * 3 ? weigh_store(1) : total;
}

static int place_of(wchar_t *path, uint64_t hash) { return store[0] && swprintf(path, PATH_ROOM + 64, L"%ls\\%016llx.dxbc", store, (unsigned long long)(hash ^ compiler)) > 0; }

static int load(const uint8_t *key, size_t length, uint64_t hash, ID3DBlob **code) {
    wchar_t path[PATH_ROOM + 64];
    Head head;
    LARGE_INTEGER size;
    DWORD got;
    int found = 0;
    if (!place_of(path, hash)) return 0;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (GetFileSizeEx(file, &size) && size.QuadPart < MOST_BYTES && ReadFile(file, &head, sizeof head, &got, NULL) && got == sizeof head && !memcmp(head.magic, MAGIC, 8) && head.compiler == compiler &&
        head.key == length && head.code && size.QuadPart == (LONGLONG)(sizeof head + (uint64_t)head.key + head.code)) {
        DWORD rest = head.key + head.code;
        uint8_t *data = malloc(rest);
        if (data && ReadFile(file, data, rest, &got, NULL) && got == rest && !memcmp(data, key, length) && hash_of(data + length, head.code) == head.check && SUCCEEDED(create_blob(head.code, code))) {
            memcpy(ID3D10Blob_GetBufferPointer(*code), data + length, head.code);
            found = 1;
        }
        free(data);
    }
    CloseHandle(file);
    return found;
}

static void save(const uint8_t *key, size_t length, uint64_t hash, ID3DBlob *code) {
    wchar_t path[PATH_ROOM + 64], part[PATH_ROOM + 128];
    size_t size = ID3D10Blob_GetBufferSize(code);
    LONG64 whole = (LONG64)(sizeof(Head) + length + size);
    if (!size || length > MOST_BYTES / 4 || size > MOST_BYTES / 4 || !place_of(path, hash)) return;
    if (InterlockedAdd64(&stored_bytes, whole) > MOST_STORED) {
        InterlockedAdd64(&stored_bytes, -whole);
        return;
    }
    if (swprintf(part, PATH_ROOM + 128, L"%ls.%lu-%lu", path, GetCurrentProcessId(), GetCurrentThreadId()) < 0) return;
    HANDLE file = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    Head head = {.compiler = compiler, .check = hash_of(ID3D10Blob_GetBufferPointer(code), size), .key = (uint32_t)length, .code = (uint32_t)size};
    memcpy(head.magic, MAGIC, 8);
    DWORD a = 0, b = 0, c = 0;
    int good = WriteFile(file, &head, sizeof head, &a, NULL) && WriteFile(file, key, (DWORD)length, &b, NULL) && WriteFile(file, ID3D10Blob_GetBufferPointer(code), (DWORD)size, &c, NULL) && a == sizeof head && b == length && c == size;
    CloseHandle(file);
    if (!good || !MoveFileExW(part, path, MOVEFILE_REPLACE_EXISTING)) DeleteFileW(part);
}

static HRESULT WINAPI compile_once(LPCVOID source, SIZE_T size, LPCSTR name, const D3D_SHADER_MACRO *macros, ID3DInclude *include, LPCSTR entry, LPCSTR target, UINT first, UINT second,
    ID3DBlob **code, ID3DBlob **errors) {
    size_t length = 0;
    uint8_t *key = !macros && !include && source && entry && target && code ? key_of(source, size, entry, target, first, second, &length) : NULL;
    if (!key) return compile(source, size, name, macros, include, entry, target, first, second, code, errors);
    uint64_t hash = hash_of(key, length);
    HRESULT result = S_OK;
    if (find(key, length, hash, code)) {
        if (errors) *errors = NULL;
    } else if (load(key, length, hash, code)) {
        if (errors) *errors = NULL;
        keep(key, length, hash, *code);
    } else {
        result = compile(source, size, name, macros, include, entry, target, first, second, code, errors);
        if (result == S_OK && *code) {
            keep(key, length, hash, *code);
            save(key, length, hash, *code);
        }
    }
    free(key);
    return result;
}

static FARPROC WINAPI find_procedure(HMODULE module, LPCSTR name) {
    FARPROC found = GetProcAddress(module, name);
    if (!found || (uintptr_t)name < 65536 || strcmp(name, "D3DCompile")) return found;
    CreateBlob create = (CreateBlob)(void *)GetProcAddress(module, "D3DCreateBlob");
    if (!create) return found;
    AcquireSRWLockExclusive(&lock);
    create_blob = create;
    compile = (Compile)(void *)found;
    open_store(module);
    ReleaseSRWLockExclusive(&lock);
    return (FARPROC)(void *)compile_once;
}

void bfgpu_keep_compiled_shaders(void *library) {
    uint8_t *base = library;
    const IMAGE_NT_HEADERS *head = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY *place = &head->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!place->VirtualAddress) return;
    for (const IMAGE_IMPORT_DESCRIPTOR *each = (const IMAGE_IMPORT_DESCRIPTOR *)(base + place->VirtualAddress); each->Name; each++) {
        if (!each->OriginalFirstThunk) continue;
        const IMAGE_THUNK_DATA *names = (const IMAGE_THUNK_DATA *)(base + each->OriginalFirstThunk);
        IMAGE_THUNK_DATA *slots = (IMAGE_THUNK_DATA *)(base + each->FirstThunk);
        for (; names->u1.AddressOfData; names++, slots++) {
            if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
            if (strcmp((const char *)((const IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData))->Name, "GetProcAddress")) continue;
            DWORD before;
            if (!VirtualProtect(slots, sizeof *slots, PAGE_READWRITE, &before)) continue;
            slots->u1.Function = (ULONGLONG)(uintptr_t)find_procedure;
            VirtualProtect(slots, sizeof *slots, before, &before);
        }
    }
}
#else
void bfgpu_keep_compiled_shaders(void *library) { (void)library; }
#endif
