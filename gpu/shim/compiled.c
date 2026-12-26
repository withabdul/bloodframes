#include "compiled.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <d3dcommon.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { BUCKETS = 512, MOST_BYTES = 64 * 1024 * 1024 };

typedef HRESULT(WINAPI *Compile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR, UINT, UINT, ID3DBlob **, ID3DBlob **);
typedef HRESULT(WINAPI *CreateBlob)(SIZE_T, ID3DBlob **);
typedef struct Known { struct Known *next; uint64_t hash; size_t key, code; uint8_t data[]; } Known;

static SRWLOCK lock = SRWLOCK_INIT;
static Compile compile;
static CreateBlob create_blob;
static Known *known[BUCKETS];
static size_t known_bytes;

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

static HRESULT WINAPI compile_once(LPCVOID source, SIZE_T size, LPCSTR name, const D3D_SHADER_MACRO *macros, ID3DInclude *include, LPCSTR entry, LPCSTR target, UINT first, UINT second,
    ID3DBlob **code, ID3DBlob **errors) {
    size_t length = 0;
    uint8_t *key = !macros && !include && source && entry && target && code ? key_of(source, size, entry, target, first, second, &length) : NULL;
    if (!key) return compile(source, size, name, macros, include, entry, target, first, second, code, errors);
    uint64_t hash = hash_of(key, length);
    HRESULT result = S_OK;
    if (find(key, length, hash, code)) {
        if (errors) *errors = NULL;
    } else {
        result = compile(source, size, name, macros, include, entry, target, first, second, code, errors);
        if (result == S_OK && *code) keep(key, length, hash, *code);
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
