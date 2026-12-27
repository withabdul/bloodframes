#include "lane.h"
#include "compiled.h"
#include "../../gl/shim/platform.h"
#if !defined(_WIN32)
#include <signal.h>
#include <sys/mman.h>
#include <time.h>
#endif
#if defined(__SSE2__)
#include <emmintrin.h>
#elif defined(__ARM_NEON)
#include <arm_neon.h>
#endif
#include <math.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

enum { LANE_STACK = 64 * 1024 * 1024, STACK_RESERVE = 256 * 1024, STACK_GUARD = 1024 * 1024, MOST_DEAD_LANES = 3, MOST_JOBS = 256, RING = 4 };
enum { STUCK_MS = 20000, PATIENCE_MS = 120000, MOST_EVENTS = 256, MOST_TEXT = 4000, MOST_SCOPES = 256, SUBMITS_AHEAD = 32, MOST_LIST = 65536 };
enum { MOST_THINGS = 1 << 20, OBJECT_BYTES = 4096, SHADER_BYTES = 1 << 22 };
static const uint64_t MOST_QUEUED = 134217728ull, MOST_GPU_BYTES = 2147483648ull, RELEASED_ENOUGH = 67108864ull;

#define PROCS(X) \
    X(CreateInstance) X(InstanceRequestAdapter) X(InstanceRelease) X(AdapterRelease) X(AdapterGetLimits) X(AdapterHasFeature) X(AdapterGetInfo) \
    X(AdapterInfoFreeMembers) X(AdapterRequestDevice) X(DeviceRelease) X(DeviceGetQueue) X(QueueRelease) X(DevicePoll) X(QueueSubmitForIndex) \
    X(QueueWriteBuffer) X(QueueWriteTexture) X(DeviceCreateBuffer) X(BufferDestroy) X(BufferRelease) X(BufferMapAsync) X(BufferGetConstMappedRange) \
    X(BufferUnmap) X(DeviceCreateTexture) X(TextureDestroy) X(TextureRelease) X(TextureCreateView) X(TextureViewRelease) X(DeviceCreateSampler) \
    X(SamplerRelease) X(DeviceCreateShaderModule) X(ShaderModuleRelease) X(DeviceCreateBindGroupLayout) X(BindGroupLayoutRelease) \
    X(DeviceCreatePipelineLayout) X(PipelineLayoutRelease) X(DeviceCreateBindGroup) X(BindGroupRelease) X(DeviceCreateComputePipeline) \
    X(ComputePipelineRelease) X(ComputePipelineGetBindGroupLayout) X(DeviceCreateRenderPipeline) X(RenderPipelineRelease) \
    X(RenderPipelineGetBindGroupLayout) X(DeviceCreateQuerySet) X(QuerySetRelease) X(DeviceCreateCommandEncoder) X(CommandEncoderFinish) \
    X(CommandEncoderRelease) X(CommandBufferRelease) X(CommandEncoderBeginRenderPass) X(CommandEncoderBeginComputePass) \
    X(CommandEncoderCopyBufferToBuffer) X(CommandEncoderCopyBufferToTexture) X(CommandEncoderCopyTextureToBuffer) \
    X(CommandEncoderCopyTextureToTexture) X(CommandEncoderClearBuffer) X(CommandEncoderResolveQuerySet) X(RenderPassEncoderEnd) \
    X(RenderPassEncoderRelease) X(RenderPassEncoderSetPipeline) X(RenderPassEncoderSetBindGroup) X(RenderPassEncoderSetVertexBuffer) \
    X(RenderPassEncoderSetIndexBuffer) X(RenderPassEncoderDraw) X(RenderPassEncoderDrawIndexed) X(RenderPassEncoderDrawIndirect) \
    X(RenderPassEncoderDrawIndexedIndirect) X(RenderPassEncoderSetViewport) X(RenderPassEncoderSetScissorRect) \
    X(RenderPassEncoderSetBlendConstant) X(RenderPassEncoderSetStencilReference) X(RenderPassEncoderBeginOcclusionQuery) \
    X(RenderPassEncoderEndOcclusionQuery) X(ComputePassEncoderEnd) X(ComputePassEncoderRelease) X(ComputePassEncoderSetPipeline) \
    X(ComputePassEncoderSetBindGroup) X(ComputePassEncoderDispatchWorkgroups) X(ComputePassEncoderDispatchWorkgroupsIndirect)

#define DECLARE_PROC(name) static WGPUProc##name p_##name;
typedef WGPUBool (*WGPUProcDevicePoll)(WGPUDevice, WGPUBool, WGPUSubmissionIndex const *);
typedef WGPUSubmissionIndex (*WGPUProcQueueSubmitForIndex)(WGPUQueue, size_t, WGPUCommandBuffer const *);
PROCS(DECLARE_PROC)

#define SMALL_LIMITS(X) \
    X(maxTextureDimension1D, 16384) X(maxTextureDimension2D, 16384) X(maxTextureDimension3D, 2048) X(maxTextureArrayLayers, 2048) X(maxBindGroups, 8) \
    X(maxBindGroupsPlusVertexBuffers, 24) X(maxBindingsPerBindGroup, 1000) X(maxDynamicUniformBuffersPerPipelineLayout, 8) \
    X(maxDynamicStorageBuffersPerPipelineLayout, 4) X(maxSampledTexturesPerShaderStage, 48) X(maxSamplersPerShaderStage, 16) \
    X(maxStorageBuffersPerShaderStage, 16) X(maxStorageTexturesPerShaderStage, 8) X(maxUniformBuffersPerShaderStage, 12) \
    X(maxUniformBufferBindingSize, 65536) X(maxStorageBufferBindingSize, 1073741824) X(minUniformBufferOffsetAlignment, 0) \
    X(minStorageBufferOffsetAlignment, 0) X(maxVertexBuffers, 8) X(maxBufferSize, 1073741824) X(maxVertexAttributes, 30) \
    X(maxVertexBufferArrayStride, 2048) X(maxInterStageShaderVariables, 28) X(maxColorAttachments, 8) X(maxColorAttachmentBytesPerSample, 128) \
    X(maxComputeWorkgroupStorageSize, 32768) X(maxComputeInvocationsPerWorkgroup, 1024) X(maxComputeWorkgroupSizeX, 1024) \
    X(maxComputeWorkgroupSizeY, 1024) X(maxComputeWorkgroupSizeZ, 1024) X(maxComputeWorkgroupsPerDimension, 65535)

enum Kind { ANY, DEVICE, BUFFER, TEXTURE, VIEW, SAMPLER, SHADER, GROUP_LAYOUT, PIPELINE_LAYOUT, GROUP, COMPUTE_PIPELINE, RENDER_PIPELINE, QUERIES, COMMANDS, BUNDLE, KINDS };
static const char *const KIND_NAMES[KINDS] = {"object", "GPUDevice", "GPUBuffer", "GPUTexture", "GPUTextureView", "GPUSampler", "GPUShaderModule", "GPUBindGroupLayout",
    "GPUPipelineLayout", "GPUBindGroup", "GPUComputePipeline", "GPURenderPipeline", "GPUQuerySet", "GPUCommandBuffer", "GPURenderBundle"};

enum Op {
    OP_FREE = 1, OP_DESTROY, OP_USE, OP_MARK, OP_PUSH, OP_POP, OP_FAIL, OP_DEVICE, OP_BUFFER, OP_TEXTURE, OP_VIEW, OP_SAMPLER, OP_SHADER, OP_GROUP_LAYOUT,
    OP_PIPELINE_LAYOUT, OP_GROUP, OP_COMPUTE_PIPELINE, OP_RENDER_PIPELINE, OP_LAYOUT_OF, OP_QUERIES, OP_WRITE_BUFFER, OP_WRITE_TEXTURE, OP_ENCODE, OP_BUNDLE, OP_SUBMIT, OP_BAD,
    OP_COPY_BUFFER = 40, OP_BUFFER_TO_TEXTURE, OP_TEXTURE_TO_BUFFER, OP_COPY_TEXTURE, OP_CLEAR_BUFFER, OP_RESOLVE_QUERIES, OP_RENDER_PASS, OP_COMPUTE_PASS,
    OP_END = 60, OP_PIPELINE, OP_BIND, OP_VERTICES, OP_INDICES, OP_DRAW, OP_DRAW_INDEXED, OP_DRAW_INDIRECT, OP_DRAW_INDEXED_INDIRECT, OP_VIEWPORT, OP_SCISSOR,
    OP_BLEND, OP_STENCIL, OP_BEGIN_QUERY, OP_END_QUERY, OP_BUNDLES, OP_DISPATCH, OP_DISPATCH_INDIRECT
};

typedef struct Dev Dev;
typedef struct Thing {
    enum Kind kind;
    int refs, bad, destroyed, width, height;
    uint32_t format, index;
    uint64_t usage, size, bytes, seen;
    Dev *dev;
    void *handle;
    struct Thing **uses;
    size_t use_count, use_room;
    Cell *cells;
    size_t cell_count;
} Thing;

typedef struct { int filter, type; char *text; double mark; } Scope;

struct Dev {
    Lane *lane;
    WGPUDevice device;
    uint32_t index;
    WGPUQueue queue;
    int gone;
    uint64_t faults;
    Scope scopes[MOST_SCOPES];
    int scope_count;
    WGPUSubmissionIndex ahead[SUBMITS_AHEAD];
    unsigned submits;
};

typedef struct { WGPUBuffer buffer; uint64_t size, row; Dev *dev; GpuFrame *frame; WGPUSubmissionIndex at; uint32_t format; int opaque, mapped; } Reading;
typedef struct Job { struct Job *next; Work work; uint64_t serial; } Job;

#if defined(_WIN32)
typedef struct { HANDLE handle; uint64_t top; } Thread;
typedef CONDITION_VARIABLE Bell;
#else
typedef struct { pthread_t handle; char *memory; } Thread;
typedef pthread_cond_t Bell;
#endif

struct Lane {
    PlatformLock lock;
    Bell changed;
    Thread thread;
    Job *first, **last;
    uint64_t posted, finished, queued;
    int jobs;
    _Atomic int64_t ticks;
    _Atomic long dead, crashed;
    Event *events, **events_end;
    int event_count;
    int op;
    double mark;
    WGPUInstance instance;
    WGPUAdapter adapter;
    Thing **things;
    size_t thing_room;
    Dev *dev;
    uint64_t bytes, stamp, released;
    Reading ring[RING];
    unsigned ring_at;
    void **arena;
    size_t arena_count, arena_room;
};

static PlatformLock library_lock = PLATFORM_LOCK_INIT;
static void *library;
static int is_loaded, prefer_warp;
static _Atomic long dead_lanes;
static PathChar chosen_folder[1024];
static _Thread_local Lane *own_lane;

#if defined(_WIN32)
static void ring(Bell *bell) { WakeAllConditionVariable(bell); }
static void wait_for_ring(Bell *bell, PlatformLock *lock) { SleepConditionVariableSRW(bell, lock, INFINITE, 0); }
static void wait_a_moment(Bell *bell, PlatformLock *lock) { SleepConditionVariableSRW(bell, lock, 500, 0); }
static uint64_t milliseconds(void) { return GetTickCount64(); }
#else
static void ring(Bell *bell) { pthread_cond_broadcast(bell); }
static void wait_for_ring(Bell *bell, PlatformLock *lock) { pthread_cond_wait(bell, lock); }
static void wait_a_moment(Bell *bell, PlatformLock *lock) {
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_nsec += 500000000;
    until.tv_sec += until.tv_nsec / 1000000000;
    until.tv_nsec %= 1000000000;
    pthread_cond_timedwait(bell, lock, &until);
}
static uint64_t milliseconds(void) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (uint64_t)now.tv_sec * 1000 + (uint64_t)now.tv_nsec / 1000000;
}
#endif

static void add_event(Lane *lane, int kind, double a, double b, const char *text, size_t size) {
    if (size > MOST_TEXT && kind != EVENT_ADAPTER) size = MOST_TEXT;
    while (size && size == MOST_TEXT && (text[size] & 0xC0) == 0x80) size--;
    lock_on(&lane->lock);
    if (kind != EVENT_ERROR || lane->event_count < MOST_EVENTS) {
        Event *e = calloc(1, sizeof *e + size + 1);
        if (e) {
            e->kind = kind;
            e->a = a;
            e->b = b;
            e->mark = lane->mark;
            e->size = size;
            if (size) memcpy(e->text, text, size);
            *lane->events_end = e;
            lane->events_end = &e->next;
            lane->event_count++;
        }
    }
    lock_off(&lane->lock);
}

static void add_event_text(Lane *lane, int kind, double a, double b, const char *text) { add_event(lane, kind, a, b, text, strlen(text)); }

Event *lane_events(Lane *lane) {
    lock_on(&lane->lock);
    Event *all = lane->events;
    lane->events = NULL;
    lane->events_end = &lane->events;
    lane->event_count = 0;
    lock_off(&lane->lock);
    return all;
}

static void mark_dead(Lane *lane, const char *reason) {
    if (atomic_exchange(&lane->dead, 1)) return;
    dead_lanes++;
    add_event_text(lane, EVENT_CRASH, lane->op, 0, reason);
    lock_on(&lane->lock);
    ring(&lane->changed);
    lock_off(&lane->lock);
}

static const char CRASHED[] = "the GPU library stopped because of an error that it cannot repair";

int lane_is_dead(Lane *lane) {
    if (lane->crashed) mark_dead(lane, CRASHED);
    return (int)lane->dead;
}

static int fail(char *message, size_t capacity, const char *stage, unsigned long code) {
    snprintf(message, capacity, "WebGPU could not start: %s failed (0x%lx)", stage, code);
    return 0;
}

static void lane_main(Lane *lane);

#if defined(_WIN32)
enum { RUST_PANIC = (int)0xE06D7363 };

static void park(void) {
    mark_dead(own_lane, CRASHED);
    for (;;) Sleep(INFINITE);
}

static LONG CALLBACK catch_panic(EXCEPTION_POINTERS *e) {
    Lane *lane = own_lane;
    if (!lane || !lane->thread.top) return EXCEPTION_CONTINUE_SEARCH;
    const EXCEPTION_RECORD *r = e->ExceptionRecord;
    int is_panic = r->ExceptionCode == (DWORD)RUST_PANIC && r->NumberParameters >= 4 && r->ExceptionInformation[3] == (ULONG_PTR)library;
    if (!is_panic && r->ExceptionCode != EXCEPTION_STACK_OVERFLOW) return EXCEPTION_CONTINUE_SEARCH;
    e->ContextRecord->Rip = (DWORD64)(uintptr_t)park;
    e->ContextRecord->Rsp = lane->thread.top;
    return EXCEPTION_CONTINUE_EXECUTION;
}

static int catch_crashes(void) { return AddVectoredExceptionHandler(1, catch_panic) != NULL; }

static DWORD WINAPI begin_thread(void *data) {
    Lane *lane = data;
    volatile uint64_t place[64];
    own_lane = lane;
    lane->thread.top = ((uint64_t)(uintptr_t)place & ~15ull) - 8;
    ULONG reserve = STACK_RESERVE;
    SetThreadStackGuarantee(&reserve);
    lane_main(lane);
    return 0;
}

static int start_thread(Lane *lane) {
    InitializeSRWLock(&lane->lock);
    InitializeConditionVariable(&lane->changed);
    lane->thread.handle = CreateThread(NULL, LANE_STACK, begin_thread, lane, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    return lane->thread.handle != NULL;
}

static void end_thread(Lane *lane, int is_finished) {
    if (is_finished) WaitForSingleObject(lane->thread.handle, INFINITE);
    CloseHandle(lane->thread.handle);
}
#else
enum { CRASH_SIGNALS = 3, THREAD_BYTES = STACK_RESERVE + STACK_GUARD + LANE_STACK };
static const int CRASHES[CRASH_SIGNALS] = {SIGABRT, SIGSEGV, SIGBUS};
static struct sigaction actions_before[CRASH_SIGNALS];

static void catch_crash(int number, siginfo_t *info, void *context) {
    Lane *lane = own_lane;
    const char *guard = lane ? lane->thread.memory + STACK_RESERVE : NULL, *place = info->si_addr;
    if (lane && (number == SIGABRT || (place >= guard && place < guard + STACK_GUARD))) {
        lane->crashed = 1;
        for (;;) pause();
    }
    int at = 0;
    while (CRASHES[at] != number) at++;
    const struct sigaction *before = &actions_before[at];
    if (before->sa_flags & SA_SIGINFO) before->sa_sigaction(number, info, context);
    else if (before->sa_handler != SIG_DFL && before->sa_handler != SIG_IGN) before->sa_handler(number);
    else {
        sigaction(number, before, NULL);
        raise(number);
    }
}

static int catch_crashes(void) {
    struct sigaction action = {.sa_sigaction = catch_crash, .sa_flags = SA_SIGINFO | SA_ONSTACK};
    sigemptyset(&action.sa_mask);
    for (int i = 0; i < CRASH_SIGNALS; i++)
        if (sigaction(CRASHES[i], &action, &actions_before[i])) return 0;
    return 1;
}

static void *begin_thread(void *data) {
    Lane *lane = data;
    own_lane = lane;
    sigaltstack(&(stack_t){.ss_sp = lane->thread.memory, .ss_size = STACK_RESERVE}, NULL);
    lane_main(lane);
    return NULL;
}

static int start_thread(Lane *lane) {
    pthread_attr_t how;
    char *memory = mmap(NULL, THREAD_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0);
    if (memory == MAP_FAILED) return 0;
    lane->thread.memory = memory;
    pthread_mutex_init(&lane->lock, NULL);
    pthread_cond_init(&lane->changed, NULL);
    pthread_attr_init(&how);
    int ok = !mprotect(memory + STACK_RESERVE, STACK_GUARD, PROT_NONE) && !pthread_attr_setstack(&how, memory + STACK_RESERVE + STACK_GUARD, LANE_STACK)
        && !pthread_create(&lane->thread.handle, &how, begin_thread, lane);
    pthread_attr_destroy(&how);
    if (!ok) munmap(memory, THREAD_BYTES);
    return ok;
}

static void end_thread(Lane *lane, int is_finished) {
    if (!is_finished) {
        pthread_detach(lane->thread.handle);
        return;
    }
    pthread_join(lane->thread.handle, NULL);
    munmap(lane->thread.memory, THREAD_BYTES);
}
#endif

void lane_prefer(const uint8_t *folder, size_t length, int warp) {
    lock_on(&library_lock);
    choose_folder(chosen_folder, folder, length);
    prefer_warp = warp;
    lock_off(&library_lock);
}

static int load_library(char *message, size_t capacity) {
    PathChar folder[1100];
    if (is_loaded) return 1;
    if (!find_folder(chosen_folder, folder, 1100)) return fail(message, capacity, "the program folder", system_error());
#if defined(_WIN32)
    static const wchar_t *const SYSTEM[] = {L"dxgi.dll", L"d3d12.dll", L"d3dcompiler_47.dll", L"dcomp.dll", L"opengl32.dll"};
    for (int i = 0; i < 5; i++) LoadLibraryExW(SYSTEM[i], NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
#endif
    if (!library) library = open_library(folder, LIBRARY_FILE("wgpu_native.dll", "libwgpu_native.so", "libwgpu_native.dylib"));
    if (!library) {
        tell_missing(message, capacity, "WebGPU needs " LIBRARY_NAME("`wgpu_native.dll`", "`libwgpu_native.so`", "`libwgpu_native.dylib`"), folder);
        return 0;
    }
#define LOAD_PROC(name) if (!(p_##name = (WGPUProc##name)symbol_of(library, "wgpu" #name))) return fail(message, capacity, "wgpu" #name, 0);
    PROCS(LOAD_PROC)
#if defined(_WIN32)
    bfgpu_keep_compiled_shaders(library);
#endif
    if (!catch_crashes()) return fail(message, capacity, "the exception handler", system_error());
    is_loaded = 1;
    return 1;
}

static void *take(Lane *lane, size_t count, size_t size) {
    if (lane->arena_count == lane->arena_room) {
        size_t room = lane->arena_room ? lane->arena_room * 2 : 32;
        void **more = realloc(lane->arena, room * sizeof *more);
        if (!more) return NULL;
        lane->arena = more;
        lane->arena_room = room;
    }
    void *out = calloc(count ? count : 1, size);
    if (out) lane->arena[lane->arena_count++] = out;
    return out;
}

static void empty_arena(Lane *lane) {
    while (lane->arena_count) free(lane->arena[--lane->arena_count]);
}

typedef struct { Lane *lane; Cell *at, *end; int broken; } Reader;

static Cell next(Reader *r) {
    static const Cell NOTHING;
    if (r->at < r->end) return *r->at++;
    r->broken = 1;
    return NOTHING;
}
static double num(Reader *r) { return next(r).n; }
static float real(Reader *r) { return (float)num(r); }
static uint64_t whole(Reader *r) {
    double v = num(r);
    if (v >= 0 && v <= 9007199254740992.0) return (uint64_t)v;
    r->broken = 1;
    return 0;
}
static uint32_t pick(Reader *r, uint32_t least, uint32_t most) {
    uint64_t v = whole(r);
    if (v >= least && v <= most) return (uint32_t)v;
    r->broken = 1;
    return least;
}
static uint32_t u32(Reader *r) { return pick(r, 0, UINT32_MAX); }
static int32_t i32(Reader *r) {
    double v = num(r);
    if (v >= -2147483648.0 && v <= 2147483647.0) return (int32_t)v;
    r->broken = 1;
    return 0;
}
static int flag(Reader *r) { return num(r) != 0; }
static size_t count_of(Reader *r) {
    uint64_t n = whole(r);
    if (n <= MOST_LIST && n <= (uint64_t)(r->end - r->at)) return (size_t)n;
    r->broken = 1;
    return 0;
}
static WGPUStringView text_of(Reader *r) {
    Blob *b = next(r).blob;
    return b ? (WGPUStringView){(const char *)b->data, b->size} : (WGPUStringView){NULL, WGPU_STRLEN};
}
static Thing *thing_at(Lane *lane, uint64_t index) { return index && index < lane->thing_room ? lane->things[index] : NULL; }
static Thing *maybe(Reader *r, enum Kind kind) {
    uint64_t index = whole(r);
    if (!index) return NULL;
    Thing *t = thing_at(r->lane, index);
    if (t && (kind == ANY || t->kind == kind)) return t;
    r->broken = 1;
    return NULL;
}
static Thing *thing(Reader *r, enum Kind kind) {
    Thing *t = maybe(r, kind);
    if (!t) r->broken = 1;
    return t;
}

static void raise_text(Dev *dev, int type, const char *text, size_t size) {
    dev->faults++;
    if (dev->gone) return;
    for (int i = dev->scope_count - 1; i >= 0; i--) {
        Scope *scope = &dev->scopes[i];
        if (scope->filter != type - 1) continue;
        if (scope->text) return;
        scope->text = calloc(1, size + 1);
        if (scope->text) memcpy(scope->text, text, size);
        scope->type = type;
        scope->mark = dev->lane->mark;
        return;
    }
    add_event(dev->lane, EVENT_ERROR, type, dev->index, text, size);
}
static void raise_error(Dev *dev, const char *text) { raise_text(dev, WGPUErrorType_Validation, text, strlen(text)); }
static void raise_heavy(Dev *dev) {
    static const char text[] = "the film uses more than 2048 MB of GPU memory";
    raise_text(dev, WGPUErrorType_OutOfMemory, text, sizeof text - 1);
}

static void on_error(WGPUDevice const *device, WGPUErrorType type, WGPUStringView text, void *data, void *unused) {
    (void)device;
    (void)unused;
    raise_text(data, type >= WGPUErrorType_Validation && type <= WGPUErrorType_Internal ? type : WGPUErrorType_Internal, text.data ? text.data : "", text.data ? text.length : 0);
}

static void on_lost(WGPUDevice const *device, WGPUDeviceLostReason reason, WGPUStringView text, void *data, void *unused) {
    (void)device;
    (void)reason;
    (void)unused;
    (void)text;
    Dev *dev = data;
    if (!dev->gone && dev->device) mark_dead(dev->lane, "the GPU stopped");
}

static void give_back(Thing *t) {
    t->dev->lane->bytes -= t->bytes;
    t->dev->lane->released += t->bytes;
    t->bytes = 0;
}

static void drop_thing(Thing *t) {
    if (!t || --t->refs > 0) return;
    if (t->handle) switch (t->kind) {
        case BUFFER: p_BufferRelease(t->handle); break;
        case TEXTURE: p_TextureRelease(t->handle); break;
        case VIEW: p_TextureViewRelease(t->handle); break;
        case SAMPLER: p_SamplerRelease(t->handle); break;
        case SHADER: p_ShaderModuleRelease(t->handle); break;
        case GROUP_LAYOUT: p_BindGroupLayoutRelease(t->handle); break;
        case PIPELINE_LAYOUT: p_PipelineLayoutRelease(t->handle); break;
        case GROUP: p_BindGroupRelease(t->handle); break;
        case COMPUTE_PIPELINE: p_ComputePipelineRelease(t->handle); break;
        case RENDER_PIPELINE: p_RenderPipelineRelease(t->handle); break;
        case QUERIES: p_QuerySetRelease(t->handle); break;
        case COMMANDS: p_CommandBufferRelease(t->handle); break;
        default: break;
    }
    if (t->dev) give_back(t);
    for (size_t i = 0; i < t->use_count; i++) drop_thing(t->uses[i]);
    free(t->uses);
    lane_free_cells(t->cells, t->cell_count);
    free(t);
}

static void use(Thing *owner, Thing *t) {
    if (!t || t->seen == owner->seen) return;
    if (owner->use_count == owner->use_room) {
        size_t room = owner->use_room ? owner->use_room * 2 : 4;
        Thing **more = realloc(owner->uses, room * sizeof *more);
        if (!more) {
            owner->bad = 1;
            return;
        }
        owner->uses = more;
        owner->use_room = room;
    }
    owner->uses[owner->use_count++] = t;
    t->refs++;
    t->seen = owner->seen;
}

static Thing *make(Lane *lane, uint32_t index, enum Kind kind) {
    if (!index || index >= MOST_THINGS || !lane->dev) return NULL;
    if (index >= lane->thing_room) {
        size_t room = lane->thing_room ? lane->thing_room : 1024;
        while (room <= index) room *= 2;
        Thing **more = realloc(lane->things, room * sizeof *more);
        if (!more) return NULL;
        memset(more + lane->thing_room, 0, (room - lane->thing_room) * sizeof *more);
        lane->things = more;
        lane->thing_room = room;
    }
    if (lane->things[index]) return NULL;
    Thing *t = calloc(1, sizeof *t);
    if (!t) return NULL;
    t->kind = kind;
    t->refs = 1;
    t->dev = lane->dev;
    t->index = index;
    t->seen = ++lane->stamp;
    lane->things[index] = t;
    return t;
}

static int charge(Thing *t, uint64_t bytes) {
    Lane *lane = t->dev->lane;
    if (bytes > MOST_GPU_BYTES || lane->bytes + bytes > MOST_GPU_BYTES) return 0;
    t->bytes = bytes;
    lane->bytes += bytes;
    return 1;
}

static int is_usable(Dev *dev, Thing *t) {
    if (!t) return 0;
    if (!t->bad && (t->handle || t->kind == BUNDLE)) return 1;
    char text[200];
    if (t->kind == COMMANDS && !t->bad) snprintf(text, sizeof text, "the GPUCommandBuffer was submitted before. Make a new one for each submit");
    else snprintf(text, sizeof text, "a %s is not valid, because an error occurred when it was made", KIND_NAMES[t->kind]);
    raise_error(dev, text);
    return 0;
}

static const Thing *gone_part(const Thing *t, uint64_t stamp) {
    if (t->destroyed) return t;
    if (t->kind == RENDER_PIPELINE || t->kind == COMPUTE_PIPELINE || t->kind == GROUP_LAYOUT) return NULL;
    for (size_t i = 0; i < t->use_count; i++) {
        Thing *part = t->uses[i];
        if (part->seen == stamp) continue;
        part->seen = stamp;
        const Thing *found = gone_part(part, stamp);
        if (found) return found;
    }
    return NULL;
}

static int finish_make(Reader *r, Thing *t, uint64_t faults) {
    if (r->broken) raise_error(t->dev, "a value in the call is not valid");
    if (!t->handle || t->dev->faults != faults) t->bad = 1;
    return !t->bad;
}

static void block_of(uint32_t format, uint32_t *bytes, uint32_t *width, uint32_t *height) {
    static const uint8_t PLAIN[] = {0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 8, 8, 8, 8, 8, 8, 8, 8, 16, 16, 16, 1, 2, 4, 8, 4, 8};
    static const uint8_t ASTC[][2] = {{4, 4}, {5, 4}, {5, 5}, {6, 5}, {6, 6}, {8, 5}, {8, 6}, {8, 8}, {10, 5}, {10, 6}, {10, 8}, {10, 10}, {12, 10}, {12, 12}};
    *width = *height = 1;
    if (format < sizeof PLAIN) *bytes = PLAIN[format];
    else if (format < 74) {
        *width = *height = 4;
        *bytes = format == 50 || format == 51 || format == 56 || format == 57 || (format >= 64 && format <= 67) || format == 70 || format == 71 ? 8 : 16;
    } else {
        *bytes = 16;
        *width = ASTC[(format - 74) / 2 % 14][0];
        *height = ASTC[(format - 74) / 2 % 14][1];
    }
}

static uint64_t texture_bytes(uint32_t format, uint32_t w, uint32_t h, uint32_t d, int is_volume, uint32_t mips, uint32_t samples) {
    uint32_t bytes, bw, bh;
    uint64_t total = 0;
    block_of(format, &bytes, &bw, &bh);
    if (w > 16384 || h > 16384 || d > 16384) return UINT64_MAX;
    for (uint32_t i = 0; i < mips && i < 16; i++) {
        uint64_t mw = (w >> i) + !(w >> i), mh = (h >> i) + !(h >> i), md = is_volume ? (d >> i) + !(d >> i) : d;
        total += (mw + bw - 1) / bw * ((mh + bh - 1) / bh) * md * bytes * samples;
    }
    return total;
}

static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView text, void *data, void *unused) {
    (void)text;
    (void)unused;
    if (status == WGPURequestAdapterStatus_Success) ((Lane *)data)->adapter = adapter;
}

static int request_adapter(Lane *lane, int warp) {
    WGPURequestAdapterOptions options = {.featureLevel = WGPUFeatureLevel_Core, .powerPreference = WGPUPowerPreference_HighPerformance, .forceFallbackAdapter = (WGPUBool)warp,
        .backendType = LIBRARY_NAME(WGPUBackendType_D3D12, WGPUBackendType_Vulkan, WGPUBackendType_Metal)};
    p_InstanceRequestAdapter(lane->instance, &options, (WGPURequestAdapterCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_adapter, .userdata1 = lane});
    return lane->adapter != NULL;
}

static const struct { const char *name; WGPUFeatureName feature; } FEATURES[] = {
    {"depth-clip-control", WGPUFeatureName_DepthClipControl}, {"depth32float-stencil8", WGPUFeatureName_Depth32FloatStencil8},
    {"texture-compression-bc", WGPUFeatureName_TextureCompressionBC}, {"texture-compression-bc-sliced-3d", WGPUFeatureName_TextureCompressionBCSliced3D},
    {"indirect-first-instance", WGPUFeatureName_IndirectFirstInstance}, {"shader-f16", WGPUFeatureName_ShaderF16}, {"rg11b10ufloat-renderable", WGPUFeatureName_RG11B10UfloatRenderable},
    {"bgra8unorm-storage", WGPUFeatureName_BGRA8UnormStorage}, {"float32-filterable", WGPUFeatureName_Float32Filterable}, {"float32-blendable", WGPUFeatureName_Float32Blendable},
    {"clip-distances", WGPUFeatureName_ClipDistances}, {"dual-source-blending", WGPUFeatureName_DualSourceBlending}, {"primitive-index", WGPUFeatureName_PrimitiveIndex}};
enum { FEATURE_COUNT = sizeof FEATURES / sizeof *FEATURES };

static WGPUInstance make_instance(void) {
    WGPUInstanceExtras extras = {.chain.sType = (WGPUSType)WGPUSType_InstanceExtras, .backends = LIBRARY_NAME(WGPUInstanceBackend_DX12, WGPUInstanceBackend_Vulkan, WGPUInstanceBackend_Metal),
        .flags = WGPUInstanceFlag_ValidationIndirectCall | WGPUInstanceFlag_DiscardHalLabels, .dx12ShaderCompiler = WGPUDx12Compiler_Fxc};
    WGPUInstanceDescriptor wanted = {.nextInChain = &extras.chain};
    return p_CreateInstance(&wanted);
}

#if defined(__linux__)
static int request_own_driver(Lane *lane) {
    static int is_chosen;
    PathChar folder[1100];
    lock_on(&library_lock);
    if (!is_chosen && find_folder(chosen_folder, folder, 1100)) use_software_driver(folder);
    is_chosen = 1;
    lock_off(&library_lock);
    if (lane->instance) p_InstanceRelease(lane->instance);
    lane->instance = make_instance();
    return lane->instance && request_adapter(lane, 1);
}
#else
static int request_own_driver(Lane *lane) { return 0; }
#endif

static void open_adapter(Lane *lane, int slow) {
    if (!lane->instance) lane->instance = make_instance();
    if (lane->adapter) p_AdapterRelease(lane->adapter);
    lane->adapter = NULL;
    int is_slow = slow || prefer_warp;
    if (!lane->instance || (!(!is_slow && request_adapter(lane, 0)) && !request_adapter(lane, is_slow = 1) && !request_own_driver(lane))) {
        add_event_text(lane, EVENT_ADAPTER, 0, 0, "");
        return;
    }
    WGPULimits limits = {0};
    WGPUAdapterInfo info = {0};
    p_AdapterGetLimits(lane->adapter, &limits);
    p_AdapterGetInfo(lane->adapter, &info);
    static const size_t ROOM = 8192;
    char *text = take(lane, ROOM, 1);
    if (!text) return;
    int at = snprintf(text, ROOM, "%.*s\x1f", (int)(info.device.length < 200 ? info.device.length : 200), info.device.data ? info.device.data : "");
    is_slow |= info.adapterType == WGPUAdapterType_CPU;
    p_AdapterInfoFreeMembers(info);
    at += snprintf(text + at, ROOM - at, "core-features-and-limits");
    for (int i = 0; i < FEATURE_COUNT; i++)
        if (p_AdapterHasFeature(lane->adapter, FEATURES[i].feature)) at += snprintf(text + at, ROOM - at, " %s", FEATURES[i].name);
#define SHOW_LIMIT(name, most) at += snprintf(text + at, ROOM - at, " " #name " %llu", (unsigned long long)(most && limits.name > (uint64_t)most ? (uint64_t)most : limits.name));
    at += snprintf(text + at, ROOM - at, "\x1f");
    SMALL_LIMITS(SHOW_LIMIT)
    add_event(lane, EVENT_ADAPTER, 1, is_slow, text, (size_t)at);
}

static void on_device(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView text, void *data, void *reason) {
    Dev *dev = data;
    if (status == WGPURequestDeviceStatus_Success) dev->device = device;
    else snprintf(reason, 600, "%.*s", (int)(text.length < 500 ? text.length : 500), text.data ? text.data : "");
}

static void run_device(Reader *r) {
    Lane *lane = r->lane;
    uint32_t index = u32(r);
    WGPULimits limits = {0};
    char reason[600] = "the values are not valid";
#define READ_LIMIT(name, most) { uint64_t v = whole(r); limits.name = (__typeof__(limits.name))v; if ((uint64_t)limits.name != v) r->broken = 1; }
    SMALL_LIMITS(READ_LIMIT)
    limits.maxImmediateSize = 0;
    size_t count = count_of(r);
    WGPUFeatureName features[FEATURE_COUNT];
    size_t known = 0;
    for (size_t i = 0; i < count; i++) {
        WGPUStringView name = text_of(r);
        for (int k = 0; k < FEATURE_COUNT && name.data; k++)
            if (known < FEATURE_COUNT && strlen(FEATURES[k].name) == name.length && !memcmp(FEATURES[k].name, name.data, name.length)) features[known++] = FEATURES[k].feature;
    }
    Dev *dev = calloc(1, sizeof *dev);
    if (dev && lane->adapter && !r->broken) {
        dev->lane = lane;
        WGPUDeviceDescriptor wanted = {.requiredFeatureCount = known, .requiredFeatures = features, .requiredLimits = &limits,
            .deviceLostCallbackInfo = {.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_lost, .userdata1 = dev}, .uncapturedErrorCallbackInfo = {.callback = on_error, .userdata1 = dev}};
        p_AdapterRequestDevice(lane->adapter, &wanted, (WGPURequestDeviceCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_device, .userdata1 = dev, .userdata2 = reason});
    }
    Dev *before = lane->dev;
    lane->dev = dev;
    Thing *t = dev && dev->device ? make(lane, index, DEVICE) : NULL;
    if (!t) {
        lane->dev = before;
        if (dev && !dev->device) free(dev);
        add_event_text(lane, EVENT_DEVICE, 0, 0, reason);
        return;
    }
    dev->index = index;
    dev->queue = p_DeviceGetQueue(dev->device);
    t->handle = dev;
    add_event_text(lane, EVENT_DEVICE, 1, 0, "");
}

static void destroy_thing(Thing *t) {
    if (t->destroyed || t->kind == DEVICE) return;
    t->destroyed = 1;
    if (t->handle && !t->bad && t->kind == BUFFER) p_BufferDestroy(t->handle);
    if (t->handle && !t->bad && t->kind == TEXTURE) p_TextureDestroy(t->handle);
    give_back(t);
}

static void end_device(Lane *lane, Dev *dev) {
    dev->gone = 1;
    for (size_t i = 0; i < lane->thing_room; i++) {
        Thing *t = lane->things[i];
        if (t && t->dev == dev && (t->kind == BUFFER || t->kind == TEXTURE)) destroy_thing(t);
    }
}

static void run_buffer(Reader *r, Thing *t) {
    WGPUBufferDescriptor d = {.label = text_of(r), .usage = pick(r, 0, 1023), .size = whole(r)};
    t->usage = d.usage;
    t->size = d.size;
    if (r->broken) return;
    if (!charge(t, d.size + OBJECT_BYTES)) raise_heavy(t->dev);
    else t->handle = (void *)p_DeviceCreateBuffer(t->dev->device, &d);
}

static void run_texture(Reader *r, Thing *t) {
    WGPUTextureDescriptor d = {.label = text_of(r), .usage = pick(r, 0, 63), .dimension = pick(r, 1, 3)};
    d.size = (WGPUExtent3D){u32(r), u32(r), u32(r)};
    d.format = pick(r, 1, 101);
    d.mipLevelCount = u32(r);
    d.sampleCount = u32(r);
    d.viewFormatCount = count_of(r);
    WGPUTextureFormat *formats = take(r->lane, d.viewFormatCount, sizeof *formats);
    if (!formats) return;
    for (size_t i = 0; i < d.viewFormatCount; i++) formats[i] = pick(r, 1, 101);
    d.viewFormats = formats;
    t->usage = d.usage;
    t->format = d.format;
    t->width = (int)d.size.width;
    t->height = (int)d.size.height;
    if (r->broken) return;
    uint64_t bytes = texture_bytes(d.format, d.size.width, d.size.height, d.size.depthOrArrayLayers, d.dimension == WGPUTextureDimension_3D, d.mipLevelCount, d.sampleCount);
    if (bytes == UINT64_MAX) raise_error(t->dev, "the texture is too large. The limit is 16384 for each side");
    else if (!charge(t, bytes + OBJECT_BYTES)) raise_heavy(t->dev);
    else t->handle = (void *)p_DeviceCreateTexture(t->dev->device, &d);
}

static void run_view(Reader *r, Thing *t) {
    Thing *from = thing(r, TEXTURE);
    WGPUTextureViewDescriptor d = {.label = text_of(r), .format = pick(r, 1, 101), .dimension = pick(r, 1, 6)};
    d.baseMipLevel = u32(r);
    d.mipLevelCount = pick(r, 1, UINT32_MAX);
    d.baseArrayLayer = u32(r);
    d.arrayLayerCount = pick(r, 1, UINT32_MAX);
    d.aspect = pick(r, 1, 3);
    if (r->broken || !is_usable(t->dev, from)) return;
    use(t, from);
    if (from->destroyed) return;
    t->handle = (void *)p_TextureCreateView(from->handle, &d);
}

static void run_sampler(Reader *r, Thing *t) {
    WGPUSamplerDescriptor d = {.label = text_of(r), .addressModeU = pick(r, 1, 3), .addressModeV = pick(r, 1, 3), .addressModeW = pick(r, 1, 3), .magFilter = pick(r, 1, 2),
        .minFilter = pick(r, 1, 2), .mipmapFilter = pick(r, 1, 2), .lodMinClamp = real(r), .lodMaxClamp = real(r), .compare = pick(r, 0, 8), .maxAnisotropy = (uint16_t)pick(r, 1, 65535)};
    if (!r->broken) t->handle = (void *)p_DeviceCreateSampler(t->dev->device, &d);
}

static void run_shader(Reader *r, Thing *t) {
    WGPUStringView label = text_of(r);
    WGPUShaderSourceWGSL source = {.chain.sType = WGPUSType_ShaderSourceWGSL, .code = text_of(r)};
    if (!source.code.data || source.code.length > SHADER_BYTES) {
        raise_error(t->dev, "the WGSL code is too long. The limit is 4 MB");
        return;
    }
    Dev *dev = t->dev;
    WGPUShaderModuleDescriptor d = {.nextInChain = &source.chain, .label = label};
    int count = dev->scope_count;
    if (count == MOST_SCOPES) return;
    dev->scopes[dev->scope_count++] = (Scope){.filter = WGPUErrorFilter_Validation};
    t->handle = (void *)p_DeviceCreateShaderModule(dev->device, &d);
    Scope found = dev->scopes[--dev->scope_count];
    if (!found.text) return;
    dev->faults--;
    add_event_text(r->lane, EVENT_SHADER, t->index, 0, found.text);
    raise_error(dev, found.text);
    free(found.text);
}

static void run_group_layout(Reader *r, Thing *t) {
    WGPUBindGroupLayoutDescriptor d = {.label = text_of(r), .entryCount = count_of(r)};
    WGPUBindGroupLayoutEntry *entries = take(r->lane, d.entryCount, sizeof *entries);
    if (!entries) return;
    for (size_t i = 0; i < d.entryCount && !r->broken; i++) {
        WGPUBindGroupLayoutEntry *e = &entries[i];
        e->binding = u32(r);
        e->visibility = pick(r, 0, 7);
        uint32_t kind = pick(r, 0, 3);
        if (kind == 0) {
            e->buffer.type = pick(r, 2, 4);
            e->buffer.hasDynamicOffset = (WGPUBool)flag(r);
            e->buffer.minBindingSize = whole(r);
        } else if (kind == 1) e->sampler.type = pick(r, 2, 4);
        else if (kind == 2) {
            e->texture.sampleType = pick(r, 2, 6);
            e->texture.viewDimension = pick(r, 1, 6);
            e->texture.multisampled = (WGPUBool)flag(r);
        } else {
            e->storageTexture.access = pick(r, 2, 4);
            e->storageTexture.format = pick(r, 1, 101);
            e->storageTexture.viewDimension = pick(r, 1, 6);
        }
    }
    d.entries = entries;
    if (!r->broken) t->handle = (void *)p_DeviceCreateBindGroupLayout(t->dev->device, &d);
}

static void run_pipeline_layout(Reader *r, Thing *t) {
    WGPUPipelineLayoutDescriptor d = {.label = text_of(r), .bindGroupLayoutCount = count_of(r)};
    WGPUBindGroupLayout *all = take(r->lane, d.bindGroupLayoutCount, sizeof *all);
    if (!all) return;
    for (size_t i = 0; i < d.bindGroupLayoutCount; i++) {
        Thing *each = thing(r, GROUP_LAYOUT);
        if (r->broken || !is_usable(t->dev, each)) return;
        all[i] = each->handle;
        use(t, each);
    }
    d.bindGroupLayouts = all;
    if (!r->broken) t->handle = (void *)p_DeviceCreatePipelineLayout(t->dev->device, &d);
}

static void run_group(Reader *r, Thing *t) {
    WGPUBindGroupDescriptor d = {.label = text_of(r)};
    Thing *layout = thing(r, GROUP_LAYOUT);
    d.entryCount = count_of(r);
    WGPUBindGroupEntry *entries = take(r->lane, d.entryCount, sizeof *entries);
    if (!entries || r->broken || !is_usable(t->dev, layout)) return;
    use(t, layout);
    for (size_t i = 0; i < d.entryCount; i++) {
        WGPUBindGroupEntry *e = &entries[i];
        e->binding = u32(r);
        Thing *part = thing(r, ANY);
        double from = num(r), size = num(r);
        if (r->broken || !is_usable(t->dev, part)) return;
        use(t, part);
        if (part->kind == SAMPLER) e->sampler = part->handle;
        else if (part->kind == VIEW) e->textureView = part->handle;
        else if (part->kind == BUFFER) {
            e->buffer = part->handle;
            if (!(from >= 0 && from <= (double)part->size) || (size == 0) || size > 9007199254740992.0) {
                raise_error(t->dev, "the offset or the size of a buffer in a GPUBindGroup is not valid");
                return;
            }
            e->offset = (uint64_t)from;
            e->size = size < 0 ? part->size - e->offset : (uint64_t)size;
            if (!e->size) {
                raise_error(t->dev, "a buffer in a GPUBindGroup has no bytes after its offset");
                return;
            }
        } else {
            r->broken = 1;
            return;
        }
    }
    d.layout = layout->handle;
    d.entries = entries;
    if (!r->broken) t->handle = (void *)p_DeviceCreateBindGroup(t->dev->device, &d);
}

static WGPUConstantEntry *constants_of(Reader *r, size_t *count) {
    *count = count_of(r);
    WGPUConstantEntry *all = take(r->lane, *count, sizeof *all);
    for (size_t i = 0; all && i < *count; i++) {
        all[i].key = text_of(r);
        all[i].value = num(r);
        if (!all[i].key.data) r->broken = 1;
    }
    if (!all) r->broken = 1;
    return all;
}

static void run_compute_pipeline(Reader *r, Thing *t) {
    WGPUComputePipelineDescriptor d = {.label = text_of(r)};
    Thing *layout = maybe(r, PIPELINE_LAYOUT), *module = thing(r, SHADER);
    d.compute.entryPoint = text_of(r);
    d.compute.constants = constants_of(r, &d.compute.constantCount);
    if (r->broken || !is_usable(t->dev, module) || (layout && !is_usable(t->dev, layout))) return;
    d.compute.module = module->handle;
    d.layout = layout ? layout->handle : NULL;
    t->handle = (void *)p_DeviceCreateComputePipeline(t->dev->device, &d);
}

static WGPUBlendComponent blend_of(Reader *r) { return (WGPUBlendComponent){.operation = pick(r, 1, 5), .srcFactor = pick(r, 1, 17), .dstFactor = pick(r, 1, 17)}; }
static WGPUStencilFaceState face_of(Reader *r) { return (WGPUStencilFaceState){.compare = pick(r, 1, 8), .failOp = pick(r, 1, 8), .depthFailOp = pick(r, 1, 8), .passOp = pick(r, 1, 8)}; }

static void run_render_pipeline(Reader *r, Thing *t) {
    Lane *lane = r->lane;
    WGPURenderPipelineDescriptor d = {.label = text_of(r)};
    WGPUDepthStencilState depth = {0};
    WGPUFragmentState fragment = {0};
    Thing *layout = maybe(r, PIPELINE_LAYOUT), *module = thing(r, SHADER), *painter = NULL;
    d.vertex.entryPoint = text_of(r);
    d.vertex.constants = constants_of(r, &d.vertex.constantCount);
    d.vertex.bufferCount = count_of(r);
    WGPUVertexBufferLayout *buffers = take(lane, d.vertex.bufferCount, sizeof *buffers);
    for (size_t i = 0; buffers && i < d.vertex.bufferCount && !r->broken; i++) {
        buffers[i].stepMode = pick(r, 1, 2);
        buffers[i].arrayStride = whole(r);
        buffers[i].attributeCount = count_of(r);
        WGPUVertexAttribute *places = take(lane, buffers[i].attributeCount, sizeof *places);
        for (size_t k = 0; places && k < buffers[i].attributeCount; k++) places[k] = (WGPUVertexAttribute){.format = pick(r, 1, 41), .offset = whole(r), .shaderLocation = u32(r)};
        buffers[i].attributes = places;
        if (!places) return;
    }
    d.vertex.buffers = buffers;
    d.primitive = (WGPUPrimitiveState){.topology = pick(r, 1, 5), .stripIndexFormat = pick(r, 0, 2), .frontFace = pick(r, 1, 2), .cullMode = pick(r, 1, 3), .unclippedDepth = (WGPUBool)flag(r)};
    if (flag(r)) {
        depth.format = pick(r, 44, 49);
        depth.depthWriteEnabled = pick(r, 0, 1);
        depth.depthCompare = pick(r, 1, 8);
        depth.stencilFront = face_of(r);
        depth.stencilBack = face_of(r);
        depth.stencilReadMask = u32(r);
        depth.stencilWriteMask = u32(r);
        depth.depthBias = i32(r);
        depth.depthBiasSlopeScale = real(r);
        depth.depthBiasClamp = real(r);
        d.depthStencil = &depth;
        if (depth.format == WGPUTextureFormat_Stencil8 && depth.depthWriteEnabled) {
            raise_error(t->dev, "stencil8 has no depth, so depthWriteEnabled must be false");
            return;
        }
    }
    d.multisample = (WGPUMultisampleState){.count = u32(r), .mask = u32(r), .alphaToCoverageEnabled = (WGPUBool)flag(r)};
    if (flag(r)) {
        painter = thing(r, SHADER);
        fragment.entryPoint = text_of(r);
        fragment.constants = constants_of(r, &fragment.constantCount);
        fragment.targetCount = count_of(r);
        WGPUColorTargetState *targets = take(lane, fragment.targetCount, sizeof *targets);
        WGPUBlendState *blends = take(lane, fragment.targetCount, sizeof *blends);
        for (size_t i = 0; targets && blends && i < fragment.targetCount && !r->broken; i++) {
            targets[i].format = pick(r, 0, 101);
            targets[i].writeMask = pick(r, 0, 15);
            if (!flag(r)) continue;
            blends[i].color = blend_of(r);
            blends[i].alpha = blend_of(r);
            targets[i].blend = &blends[i];
        }
        fragment.targets = targets;
        d.fragment = &fragment;
        if (!targets || !blends) return;
    }
    if (!buffers || r->broken || !is_usable(t->dev, module) || (layout && !is_usable(t->dev, layout)) || (painter && !is_usable(t->dev, painter))) return;
    d.vertex.module = module->handle;
    fragment.module = painter ? painter->handle : NULL;
    d.layout = layout ? layout->handle : NULL;
    t->handle = (void *)p_DeviceCreateRenderPipeline(t->dev->device, &d);
}

static void run_layout_of(Reader *r, Thing *t) {
    Thing *pipeline = thing(r, ANY);
    uint32_t index = u32(r);
    if (r->broken || !is_usable(t->dev, pipeline)) return;
    if (pipeline->kind == RENDER_PIPELINE) t->handle = (void *)p_RenderPipelineGetBindGroupLayout(pipeline->handle, index);
    else if (pipeline->kind == COMPUTE_PIPELINE) t->handle = (void *)p_ComputePipelineGetBindGroupLayout(pipeline->handle, index);
    else r->broken = 1;
}

static void run_queries(Reader *r, Thing *t) {
    WGPUQuerySetDescriptor d = {.label = text_of(r), .type = WGPUQueryType_Occlusion, .count = pick(r, 0, 4096)};
    if (r->broken) return;
    if (!charge(t, OBJECT_BYTES + d.count * 8ull)) raise_heavy(t->dev);
    else t->handle = (void *)p_DeviceCreateQuerySet(t->dev->device, &d);
}

static void run_write_buffer(Reader *r, Dev *dev) {
    Thing *to = thing(r, BUFFER);
    uint64_t from = whole(r);
    Blob *data = next(r).blob;
    if (!data || r->broken || !is_usable(dev, to)) return;
    if (to->destroyed) raise_error(dev, "writeBuffer() uses a destroyed GPUBuffer");
    else if (data->size) p_QueueWriteBuffer(dev->queue, to->handle, from, data->data, data->size);
}

static WGPUTexelCopyTextureInfo place_of(Reader *r, Thing **texture) {
    *texture = thing(r, TEXTURE);
    WGPUTexelCopyTextureInfo place = {.mipLevel = u32(r)};
    place.origin = (WGPUOrigin3D){u32(r), u32(r), u32(r)};
    place.aspect = pick(r, 1, 3);
    place.texture = *texture ? (*texture)->handle : NULL;
    return place;
}
static uint32_t stride_of(Reader *r) {
    double v = num(r);
    if (v < 0) return WGPU_COPY_STRIDE_UNDEFINED;
    if (v >= 1 && v < 4294967295.0) return (uint32_t)v;
    r->broken = 1;
    return WGPU_COPY_STRIDE_UNDEFINED;
}
static WGPUTexelCopyBufferLayout rows_of(Reader *r) { return (WGPUTexelCopyBufferLayout){.offset = whole(r), .bytesPerRow = stride_of(r), .rowsPerImage = stride_of(r)}; }
static WGPUExtent3D extent_of(Reader *r) { return (WGPUExtent3D){u32(r), u32(r), u32(r)}; }

static void run_write_texture(Reader *r, Dev *dev) {
    Thing *to;
    WGPUTexelCopyTextureInfo place = place_of(r, &to);
    WGPUTexelCopyBufferLayout rows = rows_of(r);
    WGPUExtent3D size = extent_of(r);
    Blob *data = next(r).blob;
    if (!data || r->broken || !is_usable(dev, to)) {
        if (r->broken) raise_error(dev, "a value in writeTexture() is not valid");
        return;
    }
    if (to->destroyed) raise_error(dev, "writeTexture() uses a destroyed GPUTexture");
    else p_QueueWriteTexture(dev->queue, &place, data->data, data->size, &rows, &size);
}

typedef struct { Dev *dev; Thing *owner; WGPURenderPassEncoder draw; WGPUComputePassEncoder compute; int depth; } Pass;

static int joins(Pass *p, Reader *r, Thing *t) {
    if (r->broken || !is_usable(p->dev, t)) {
        p->owner->bad = 1;
        return 0;
    }
    use(p->owner, t);
    return 1;
}

static void run_pass(Reader *r, Pass *p) {
    while (r->at < r->end && !r->broken) {
        r->lane->ticks++;
        uint32_t op = u32(r);
        switch (op) {
            case OP_END: return;
            case OP_PIPELINE: {
                Thing *t = thing(r, p->draw ? RENDER_PIPELINE : COMPUTE_PIPELINE);
                if (!joins(p, r, t)) break;
                if (p->draw) p_RenderPassEncoderSetPipeline(p->draw, t->handle);
                else p_ComputePassEncoderSetPipeline(p->compute, t->handle);
                break;
            }
            case OP_BIND: {
                uint32_t index = u32(r), offsets[32];
                Thing *t = maybe(r, GROUP);
                size_t count = count_of(r);
                if (count > 32) r->broken = 1;
                for (size_t i = 0; i < count && !r->broken; i++) offsets[i] = u32(r);
                if (r->broken || (t && !joins(p, r, t))) break;
                if (index >= 8) {
                    raise_error(p->dev, "the index of setBindGroup() is too large");
                    p->owner->bad = 1;
                } else if (p->draw) p_RenderPassEncoderSetBindGroup(p->draw, index, t ? t->handle : NULL, count, offsets);
                else p_ComputePassEncoderSetBindGroup(p->compute, index, t ? t->handle : NULL, count, offsets);
                break;
            }
            case OP_DISPATCH: {
                uint32_t x = u32(r), y = u32(r), z = u32(r);
                if (r->broken || !p->compute) r->broken = 1;
                else p_ComputePassEncoderDispatchWorkgroups(p->compute, x, y, z);
                break;
            }
            case OP_DISPATCH_INDIRECT: {
                Thing *t = thing(r, BUFFER);
                uint64_t at = whole(r);
                if (!p->compute) r->broken = 1;
                if (joins(p, r, t)) p_ComputePassEncoderDispatchWorkgroupsIndirect(p->compute, t->handle, at);
                break;
            }
            default:
                if (!p->draw) {
                    r->broken = 1;
                    break;
                }
                switch (op) {
                    case OP_VERTICES: {
                        uint32_t slot = u32(r);
                        Thing *t = maybe(r, BUFFER);
                        uint64_t from = whole(r);
                        double size = num(r);
                        if (!t && !r->broken) break;
                        if (!joins(p, r, t)) break;
                        if (slot >= 16) {
                            raise_error(p->dev, "the slot of setVertexBuffer() is too large");
                            p->owner->bad = 1;
                        } else if (size != 0 && !(size < 0 && from >= t->size)) p_RenderPassEncoderSetVertexBuffer(p->draw, slot, t->handle, from, size < 0 ? WGPU_WHOLE_SIZE : (uint64_t)size);
                        break;
                    }
                    case OP_INDICES: {
                        Thing *t = thing(r, BUFFER);
                        uint32_t format = pick(r, 1, 2);
                        uint64_t from = whole(r);
                        double size = num(r);
                        if (!joins(p, r, t)) break;
                        if (size != 0 && !(size < 0 && from >= t->size)) p_RenderPassEncoderSetIndexBuffer(p->draw, t->handle, format, from, size < 0 ? WGPU_WHOLE_SIZE : (uint64_t)size);
                        break;
                    }
                    case OP_DRAW: {
                        uint32_t v[4] = {u32(r), u32(r), u32(r), u32(r)};
                        if (!r->broken) p_RenderPassEncoderDraw(p->draw, v[0], v[1], v[2], v[3]);
                        break;
                    }
                    case OP_DRAW_INDEXED: {
                        uint32_t v[3] = {u32(r), u32(r), u32(r)};
                        int32_t base = i32(r);
                        uint32_t first = u32(r);
                        if (!r->broken) p_RenderPassEncoderDrawIndexed(p->draw, v[0], v[1], v[2], base, first);
                        break;
                    }
                    case OP_DRAW_INDIRECT: case OP_DRAW_INDEXED_INDIRECT: {
                        Thing *t = thing(r, BUFFER);
                        uint64_t at = whole(r);
                        if (!joins(p, r, t)) break;
                        if (op == OP_DRAW_INDIRECT) p_RenderPassEncoderDrawIndirect(p->draw, t->handle, at);
                        else p_RenderPassEncoderDrawIndexedIndirect(p->draw, t->handle, at);
                        break;
                    }
                    case OP_VIEWPORT: {
                        float v[6];
                        for (int i = 0; i < 6; i++) v[i] = real(r);
                        if (!r->broken) p_RenderPassEncoderSetViewport(p->draw, v[0], v[1], v[2], v[3], v[4], v[5]);
                        break;
                    }
                    case OP_SCISSOR: {
                        uint32_t v[4] = {u32(r), u32(r), u32(r), u32(r)};
                        if (!r->broken) p_RenderPassEncoderSetScissorRect(p->draw, v[0], v[1], v[2], v[3]);
                        break;
                    }
                    case OP_BLEND: {
                        WGPUColor color = {num(r), num(r), num(r), num(r)};
                        if (!r->broken) p_RenderPassEncoderSetBlendConstant(p->draw, &color);
                        break;
                    }
                    case OP_STENCIL: p_RenderPassEncoderSetStencilReference(p->draw, u32(r)); break;
                    case OP_BEGIN_QUERY: p_RenderPassEncoderBeginOcclusionQuery(p->draw, u32(r)); break;
                    case OP_END_QUERY: p_RenderPassEncoderEndOcclusionQuery(p->draw); break;
                    case OP_BUNDLES: {
                        size_t count = count_of(r);
                        for (size_t i = 0; i < count; i++) {
                            Thing *t = thing(r, BUNDLE);
                            if (p->depth || !joins(p, r, t)) break;
                            Reader inner = {.lane = r->lane, .at = t->cells, .end = t->cells + t->cell_count};
                            p->depth++;
                            run_pass(&inner, p);
                            p->depth--;
                            r->broken |= inner.broken;
                        }
                        break;
                    }
                    default: r->broken = 1;
                }
        }
    }
}

static void begin_render(Reader *r, Dev *dev, Thing *owner, WGPUCommandEncoder encoder) {
    WGPURenderPassDescriptor d = {.label = {NULL, WGPU_STRLEN}, .colorAttachmentCount = pick(r, 0, 8)};
    WGPURenderPassColorAttachment colors[8] = {0};
    WGPURenderPassDepthStencilAttachment depth = {0};
    Pass pass = {.dev = dev, .owner = owner};
    int good = 1;
    for (size_t i = 0; i < d.colorAttachmentCount; i++) {
        Thing *view = maybe(r, VIEW);
        double slice = num(r);
        Thing *resolve = maybe(r, VIEW);
        colors[i].depthSlice = slice >= 0 && slice < 4294967295.0 ? (uint32_t)slice : WGPU_DEPTH_SLICE_UNDEFINED;
        colors[i].loadOp = pick(r, 1, 2);
        colors[i].storeOp = pick(r, 1, 2);
        colors[i].clearValue = (WGPUColor){num(r), num(r), num(r), num(r)};
        if (view && (good &= joins(&pass, r, view))) colors[i].view = view->handle;
        if (resolve && (good &= joins(&pass, r, resolve))) colors[i].resolveTarget = resolve->handle;
    }
    if (flag(r)) {
        Thing *view = thing(r, VIEW);
        depth.depthLoadOp = pick(r, 0, 2);
        depth.depthStoreOp = pick(r, 0, 2);
        depth.depthClearValue = real(r);
        depth.depthReadOnly = (WGPUBool)flag(r);
        depth.stencilLoadOp = pick(r, 0, 2);
        depth.stencilStoreOp = pick(r, 0, 2);
        depth.stencilClearValue = u32(r);
        depth.stencilReadOnly = (WGPUBool)flag(r);
        if (good &= joins(&pass, r, view)) depth.view = view->handle;
        d.depthStencilAttachment = &depth;
    }
    Thing *queries = maybe(r, QUERIES);
    if (queries && (good &= joins(&pass, r, queries))) d.occlusionQuerySet = queries->handle;
    d.colorAttachments = colors;
    if (r->broken || !good) {
        r->broken |= good;
        owner->bad = 1;
        return;
    }
    pass.draw = p_CommandEncoderBeginRenderPass(encoder, &d);
    run_pass(r, &pass);
    p_RenderPassEncoderEnd(pass.draw);
    p_RenderPassEncoderRelease(pass.draw);
}

static void run_encoder_op(Reader *r, Dev *dev, Thing *owner, WGPUCommandEncoder encoder) {
    Pass pass = {.dev = dev, .owner = owner};
    uint32_t op = u32(r);
    switch (op) {
        case OP_RENDER_PASS: begin_render(r, dev, owner, encoder); break;
        case OP_COMPUTE_PASS: {
            WGPUComputePassDescriptor d = {.label = {NULL, WGPU_STRLEN}};
            pass.compute = p_CommandEncoderBeginComputePass(encoder, &d);
            run_pass(r, &pass);
            p_ComputePassEncoderEnd(pass.compute);
            p_ComputePassEncoderRelease(pass.compute);
            break;
        }
        case OP_COPY_BUFFER: {
            Thing *from = thing(r, BUFFER);
            uint64_t a = whole(r);
            Thing *to = thing(r, BUFFER);
            uint64_t b = whole(r);
            double size = num(r);
            if (!joins(&pass, r, from) || !joins(&pass, r, to)) break;
            p_CommandEncoderCopyBufferToBuffer(encoder, from->handle, a, to->handle, b, size < 0 ? (a < from->size ? from->size - a : 0) : (uint64_t)size);
            break;
        }
        case OP_BUFFER_TO_TEXTURE: case OP_TEXTURE_TO_BUFFER: {
            Thing *buffer = thing(r, BUFFER), *texture;
            WGPUTexelCopyBufferInfo rows = {.layout = rows_of(r), .buffer = buffer ? buffer->handle : NULL};
            WGPUTexelCopyTextureInfo place = place_of(r, &texture);
            WGPUExtent3D size = extent_of(r);
            if (!joins(&pass, r, buffer) || !joins(&pass, r, texture)) break;
            if (op == OP_BUFFER_TO_TEXTURE) p_CommandEncoderCopyBufferToTexture(encoder, &rows, &place, &size);
            else p_CommandEncoderCopyTextureToBuffer(encoder, &place, &rows, &size);
            break;
        }
        case OP_COPY_TEXTURE: {
            Thing *from, *to;
            WGPUTexelCopyTextureInfo a = place_of(r, &from), b = place_of(r, &to);
            WGPUExtent3D size = extent_of(r);
            if (joins(&pass, r, from) && joins(&pass, r, to)) p_CommandEncoderCopyTextureToTexture(encoder, &a, &b, &size);
            break;
        }
        case OP_CLEAR_BUFFER: {
            Thing *t = thing(r, BUFFER);
            uint64_t from = whole(r);
            double size = num(r);
            if (joins(&pass, r, t) && size != 0 && !(size < 0 && from == t->size)) p_CommandEncoderClearBuffer(encoder, t->handle, from, size < 0 ? WGPU_WHOLE_SIZE : (uint64_t)size);
            break;
        }
        case OP_RESOLVE_QUERIES: {
            Thing *queries = thing(r, QUERIES);
            uint32_t first = u32(r), count = u32(r);
            Thing *to = thing(r, BUFFER);
            uint64_t at = whole(r);
            if (joins(&pass, r, queries) && joins(&pass, r, to)) p_CommandEncoderResolveQuerySet(encoder, queries->handle, first, count, to->handle, at);
            break;
        }
        default: r->broken = 1;
    }
}

static void run_encode(Reader *r, Thing *t) {
    size_t count = (size_t)whole(r);
    if (r->broken || count > (size_t)(r->end - r->at)) {
        r->broken = 1;
        return;
    }
    Reader inner = {.lane = r->lane, .at = r->at, .end = r->at + count};
    r->at += count;
    uint64_t faults = t->dev->faults;
    WGPUCommandEncoderDescriptor d = {.label = {NULL, WGPU_STRLEN}};
    WGPUCommandEncoder encoder = p_DeviceCreateCommandEncoder(t->dev->device, &d);
    while (inner.at < inner.end && !inner.broken && !t->bad) run_encoder_op(&inner, t->dev, t, encoder);
    r->broken |= inner.broken;
    if (!inner.broken && !t->bad && t->dev->faults == faults) t->handle = (void *)p_CommandEncoderFinish(encoder, NULL);
    p_CommandEncoderRelease(encoder);
}

static void run_bundle(Reader *r, Thing *t) {
    size_t count = (size_t)whole(r);
    if (r->broken || count > (size_t)(r->end - r->at)) {
        r->broken = 1;
        return;
    }
    t->cells = calloc(count ? count : 1, sizeof *t->cells);
    if (!t->cells) return;
    for (size_t i = 0; i < count; i++) t->cells[i].n = r->at[i].n;
    t->cell_count = count;
    t->handle = NULL;
    r->at += count;
}

static void run_submit(Reader *r, Dev *dev) {
    size_t count = count_of(r);
    WGPUCommandBuffer *all = take(r->lane, count, sizeof *all);
    Thing **things = take(r->lane, count, sizeof *things);
    int good = all && things;
    for (size_t i = 0; i < count && good; i++) {
        Thing *t = things[i] = thing(r, COMMANDS);
        if (r->broken || !is_usable(dev, t)) {
            good = 0;
            break;
        }
        const Thing *gone = gone_part(t, ++r->lane->stamp);
        if (gone || t->dev != dev) {
            char text[120];
            snprintf(text, sizeof text, gone ? "submit() uses a destroyed %s" : "submit() uses a GPUCommandBuffer of a different device", gone ? KIND_NAMES[gone->kind] : "");
            raise_error(dev, text);
            good = 0;
        }
        all[i] = t->handle;
        for (size_t k = 0; k < i; k++) if (things[k] == t) good = 0;
    }
    if (good) {
        dev->ahead[dev->submits++ % SUBMITS_AHEAD] = p_QueueSubmitForIndex(dev->queue, count, all);
        if (dev->submits >= SUBMITS_AHEAD && dev->submits % (SUBMITS_AHEAD / 2) == 0) p_DevicePoll(dev->device, 1, &dev->ahead[(dev->submits + SUBMITS_AHEAD / 2) % SUBMITS_AHEAD]);
    }
    for (size_t i = 0; things && i < count && things[i]; i++) {
        if (things[i]->handle) p_CommandBufferRelease(things[i]->handle);
        things[i]->handle = NULL;
    }
}

static void pop_scope(Reader *r, Dev *dev) {
    double token = num(r);
    if (!dev->scope_count) {
        add_event_text(r->lane, EVENT_SCOPE, token, 0, "");
        return;
    }
    Scope *scope = &dev->scopes[--dev->scope_count];
    double mark = r->lane->mark;
    r->lane->mark = scope->text ? scope->mark : mark;
    add_event_text(r->lane, EVENT_SCOPE, token, scope->text ? scope->type : 0, scope->text ? scope->text : "");
    r->lane->mark = mark;
    free(scope->text);
    *scope = (Scope){0};
}

typedef void Maker(Reader *, Thing *);
static const struct { enum Kind kind; Maker *run; } MAKERS[] = {
    [OP_BUFFER] = {BUFFER, run_buffer}, [OP_TEXTURE] = {TEXTURE, run_texture}, [OP_VIEW] = {VIEW, run_view}, [OP_SAMPLER] = {SAMPLER, run_sampler}, [OP_SHADER] = {SHADER, run_shader},
    [OP_GROUP_LAYOUT] = {GROUP_LAYOUT, run_group_layout}, [OP_PIPELINE_LAYOUT] = {PIPELINE_LAYOUT, run_pipeline_layout}, [OP_GROUP] = {GROUP, run_group},
    [OP_COMPUTE_PIPELINE] = {COMPUTE_PIPELINE, run_compute_pipeline}, [OP_RENDER_PIPELINE] = {RENDER_PIPELINE, run_render_pipeline}, [OP_LAYOUT_OF] = {GROUP_LAYOUT, run_layout_of},
    [OP_QUERIES] = {QUERIES, run_queries}, [OP_ENCODE] = {COMMANDS, run_encode}, [OP_BUNDLE] = {BUNDLE, run_bundle}};

static void free_thing(Lane *lane, uint64_t index) {
    Thing *t = thing_at(lane, index);
    if (!t || t->kind == DEVICE) return;
    lane->things[index] = NULL;
    drop_thing(t);
}

static void run_op(Reader *r) {
    Lane *lane = r->lane;
    size_t length = (size_t)whole(r);
    if (r->broken || length > (size_t)(r->end - r->at)) {
        r->broken = 1;
        return;
    }
    Reader own = {.lane = lane, .at = r->at, .end = r->at + length};
    r->at += length;
    uint32_t op = u32(&own);
    lane->op = (int)op;
    if (op == OP_FREE) {
        free_thing(lane, whole(&own));
        return;
    }
    if (op == OP_DEVICE) {
        run_device(&own);
        return;
    }
    if (op == OP_USE) {
        Thing *t = thing(&own, DEVICE);
        if (t) lane->dev = t->dev;
        return;
    }
    if (op == OP_MARK) {
        lane->mark = num(&own);
        return;
    }
    Dev *dev = lane->dev;
    if (!dev) return;
    if (op < sizeof MAKERS / sizeof *MAKERS && MAKERS[op].run) {
        Thing *t = make(lane, u32(&own), MAKERS[op].kind);
        if (!t) return;
        uint64_t faults = dev->faults;
        if (dev->gone) t->bad = 1;
        else {
            MAKERS[op].run(&own, t);
            if (t->kind == BUNDLE) t->bad |= own.broken;
            else finish_make(&own, t, faults);
        }
        return;
    }
    switch (op) {
        case OP_DESTROY: {
            Thing *t = thing(&own, ANY);
            if (!t) break;
            if (t->kind == DEVICE) end_device(lane, t->dev);
            else destroy_thing(t);
            break;
        }
        case OP_PUSH: {
            int filter = (int)pick(&own, 1, 3);
            if (dev->scope_count < MOST_SCOPES - 1) dev->scopes[dev->scope_count++] = (Scope){.filter = filter};
            break;
        }
        case OP_POP: pop_scope(&own, dev); break;
        case OP_BAD: {
            uint32_t index = u32(&own), kind = pick(&own, BUFFER, BUNDLE);
            WGPUStringView text = text_of(&own);
            Thing *t = make(lane, index, kind);
            if (!t) break;
            t->bad = 1;
            if (text.data) raise_text(dev, WGPUErrorType_Validation, text.data, text.length);
            break;
        }
        case OP_FAIL: {
            uint32_t type = pick(&own, 2, 4);
            WGPUStringView text = text_of(&own);
            if (text.data) raise_text(dev, (int)type, text.data, text.length);
            break;
        }
        case OP_WRITE_BUFFER: if (!dev->gone) run_write_buffer(&own, dev); break;
        case OP_WRITE_TEXTURE: if (!dev->gone) run_write_texture(&own, dev); break;
        case OP_SUBMIT: if (!dev->gone) run_submit(&own, dev); break;
        default: break;
    }
}

static void on_mapped(WGPUMapAsyncStatus status, WGPUStringView text, void *data, void *unused) {
    (void)text;
    (void)unused;
    *(int *)data = status == WGPUMapAsyncStatus_Success ? 1 : -1;
}

static WGPUBufferMapCallbackInfo tell(int *state) { return (WGPUBufferMapCallbackInfo){.mode = WGPUCallbackMode_AllowSpontaneous, .callback = on_mapped, .userdata1 = state}; }

static uint8_t byte_of_half(uint16_t h) {
    if (h & 0x8000 || h < 0x1000) return 0;
    if (h >= 0x3C00) return h > 0x7C00 ? 0 : 255;
    float v = ldexpf((float)((h & 1023) | 1024), (h >> 10) - 25);
    return (uint8_t)(v * 255.0f + 0.5f);
}

static void store_row(uint8_t *out, const uint8_t *in, int width, uint32_t format, int opaque) {
    static uint8_t halves[65536];
    static _Atomic int has_halves;
    if (format == WGPUTextureFormat_RGBA16Float) {
        if (!has_halves) {
            for (int i = 0; i < 65536; i++) halves[i] = byte_of_half((uint16_t)i);
            has_halves = 1;
        }
        const uint16_t *from = (const uint16_t *)in;
        for (int i = 0; i < width; i++) {
            out[i * 4] = halves[from[i * 4 + 2]];
            out[i * 4 + 1] = halves[from[i * 4 + 1]];
            out[i * 4 + 2] = halves[from[i * 4]];
            out[i * 4 + 3] = halves[from[i * 4 + 3]];
        }
        in = out;
        format = WGPUTextureFormat_BGRA8Unorm;
    }
    int swaps = format == WGPUTextureFormat_RGBA8Unorm || format == WGPUTextureFormat_RGBA8UnormSrgb, i = 0;
#if defined(__SSE2__)
    const __m128i full = _mm_set1_epi32((int)0xFF000000), green = _mm_set1_epi32((int)0xFF00FF00), low = _mm_set1_epi32(255);
    for (; i + 4 <= width; i += 4) {
        __m128i v = _mm_loadu_si128((const __m128i *)(in + i * 4));
        if (swaps) v = _mm_or_si128(_mm_and_si128(v, green), _mm_or_si128(_mm_slli_epi32(_mm_and_si128(v, low), 16), _mm_and_si128(_mm_srli_epi32(v, 16), low)));
        if (opaque) v = _mm_or_si128(v, full);
        else {
            __m128i a = _mm_srli_epi32(v, 24);
            a = _mm_or_si128(a, _mm_slli_epi32(a, 8));
            v = _mm_min_epu8(v, _mm_or_si128(a, _mm_slli_epi32(a, 16)));
        }
        _mm_storeu_si128((__m128i *)(out + i * 4), v);
    }
#elif defined(__ARM_NEON)
    for (; i + 16 <= width; i += 16) {
        uint8x16x4_t v = vld4q_u8(in + i * 4);
        const uint8x16_t first = v.val[0], alpha = opaque ? vdupq_n_u8(255) : v.val[3];
        if (swaps) {
            v.val[0] = v.val[2];
            v.val[2] = first;
        }
        for (int k = 0; k < 4; k++) v.val[k] = vminq_u8(v.val[k], alpha);
        if (opaque) v.val[3] = alpha;
        vst4q_u8(out + i * 4, v);
    }
#endif
    for (; i < width; i++) {
        uint8_t c[4] = {in[i * 4 + (swaps ? 2 : 0)], in[i * 4 + 1], in[i * 4 + (swaps ? 0 : 2)], opaque ? 255 : in[i * 4 + 3]};
        for (int k = 0; k < 4; k++) out[i * 4 + k] = c[k] < c[3] ? c[k] : c[3];
    }
}

static void finish_frame(GpuFrame *f) { f->busy = 0; }

static void collect(Lane *lane, Reading *r) {
    if (!r->frame) return;
    p_DevicePoll(r->dev->device, 1, &r->at);
    if (!r->mapped) p_DevicePoll(r->dev->device, 1, NULL);
    const uint8_t *from = r->mapped == 1 ? p_BufferGetConstMappedRange(r->buffer, 0, (size_t)(r->row * (uint64_t)r->frame->height)) : NULL;
    if (from) {
        for (int y = 0; y < r->frame->height; y++) store_row(r->frame->pixels + (size_t)y * (size_t)r->frame->width * 4, from + (size_t)y * r->row, r->frame->width, r->format, r->opaque);
        p_BufferUnmap(r->buffer);
    } else mark_dead(lane, "the GPU did not give the pixels of a canvas");
    finish_frame(r->frame);
    r->frame = NULL;
}

static void shoot(Lane *lane, const Work *w) {
    Thing *t = thing_at(lane, w->thing);
    GpuFrame *f = w->frame;
    memset(f->pixels, 0, (size_t)f->width * (size_t)f->height * 4);
    if (!t || t->kind != TEXTURE || t->bad || t->destroyed || t->dev->gone || t->width != f->width || t->height != f->height) {
        if (w->opaque && t) for (size_t i = 3; i < (size_t)f->width * (size_t)f->height * 4; i += 4) f->pixels[i] = 255;
        finish_frame(f);
        return;
    }
    Reading *r = &lane->ring[lane->ring_at++ % RING];
    collect(lane, r);
    uint64_t row = ((uint64_t)f->width * (t->format == WGPUTextureFormat_RGBA16Float ? 8 : 4) + 255) & ~255ull, size = row * (uint64_t)f->height;
    if (r->buffer && (r->dev != t->dev || r->size != size)) {
        p_BufferDestroy(r->buffer);
        p_BufferRelease(r->buffer);
        r->buffer = NULL;
    }
    if (!r->buffer) r->buffer = p_DeviceCreateBuffer(t->dev->device, &(WGPUBufferDescriptor){.label = {NULL, WGPU_STRLEN}, .usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst, .size = size});
    r->dev = t->dev;
    r->size = size;
    r->row = row;
    r->format = t->format;
    r->opaque = w->opaque;
    r->mapped = 0;
    uint64_t faults = t->dev->faults;
    WGPUCommandEncoder encoder = p_DeviceCreateCommandEncoder(t->dev->device, &(WGPUCommandEncoderDescriptor){.label = {NULL, WGPU_STRLEN}});
    WGPUTexelCopyTextureInfo from = {.texture = t->handle, .aspect = WGPUTextureAspect_All};
    WGPUTexelCopyBufferInfo to = {.layout = {.bytesPerRow = (uint32_t)row, .rowsPerImage = (uint32_t)f->height}, .buffer = r->buffer};
    p_CommandEncoderCopyTextureToBuffer(encoder, &from, &to, &(WGPUExtent3D){(uint32_t)f->width, (uint32_t)f->height, 1});
    WGPUCommandBuffer commands = t->dev->faults == faults ? p_CommandEncoderFinish(encoder, NULL) : NULL;
    p_CommandEncoderRelease(encoder);
    if (!commands || t->dev->faults != faults) {
        if (commands) p_CommandBufferRelease(commands);
        mark_dead(lane, "the GPU could not copy the pixels of a canvas");
        finish_frame(f);
        return;
    }
    r->at = p_QueueSubmitForIndex(t->dev->queue, 1, &commands);
    p_CommandBufferRelease(commands);
    p_BufferMapAsync(r->buffer, WGPUMapMode_Read, 0, (size_t)size, tell(&r->mapped));
    r->frame = f;
}

static void read_buffer(Lane *lane, const Work *w) {
    Thing *t = thing_at(lane, w->thing);
    int state = 0;
    if (!t || t->kind != BUFFER || t->bad || t->destroyed || t->dev->gone || !(t->usage & WGPUBufferUsage_MapRead) || w->from > t->size || w->size > t->size - w->from || !w->size) return;
    p_BufferMapAsync(t->handle, WGPUMapMode_Read, w->from, w->size, tell(&state));
    p_DevicePoll(t->dev->device, 1, NULL);
    const void *from = state == 1 ? p_BufferGetConstMappedRange(t->handle, w->from, w->size) : NULL;
    if (from) memcpy(w->out, from, w->size);
    if (state == 1) p_BufferUnmap(t->handle);
    else mark_dead(lane, "the GPU did not give the bytes of a buffer");
}

static void close_all(Lane *lane) {
    for (int i = 0; i < RING; i++) {
        if (lane->ring[i].frame) finish_frame(lane->ring[i].frame);
        if (lane->ring[i].buffer) p_BufferRelease(lane->ring[i].buffer);
    }
    for (int devices = 0; devices < 2; devices++)
        for (size_t i = 0; i < lane->thing_room; i++) {
            Thing *t = lane->things[i];
            if (!t || (t->kind == DEVICE) != devices) continue;
            lane->things[i] = NULL;
            if (devices) {
                Dev *dev = t->dev;
                dev->gone = 1;
                p_QueueRelease(dev->queue);
                p_DeviceRelease(dev->device);
                for (int k = 0; k < dev->scope_count; k++) free(dev->scopes[k].text);
                free(dev);
                free(t);
            } else drop_thing(t);
        }
    if (lane->adapter) p_AdapterRelease(lane->adapter);
    if (lane->instance) p_InstanceRelease(lane->instance);
}

static void run_work(Lane *lane, Work *w) {
    switch (w->kind) {
        case RUN_BATCH: {
            Reader r = {.lane = lane, .at = w->cells, .end = w->cells + w->count};
            while (r.at < r.end && !r.broken && !lane->dead) {
                lane->ticks++;
                run_op(&r);
                empty_arena(lane);
            }
            if (lane->released < RELEASED_ENOUGH || lane->dead || !lane->dev || lane->dev->gone) break;
            lane->released = 0;
            p_DevicePoll(lane->dev->device, 0, NULL);
            break;
        }
        case RUN_SHOOT: shoot(lane, w); break;
        case RUN_SETTLE: for (int i = 0; i < RING; i++) collect(lane, &lane->ring[i]); break;
        case RUN_READ: read_buffer(lane, w); break;
        case RUN_OPEN: open_adapter(lane, w->slow); break;
        case RUN_CLOSE: close_all(lane); break;
    }
    empty_arena(lane);
}

static void lane_main(Lane *lane) {
    for (;;) {
        lock_on(&lane->lock);
        while (!lane->first) wait_for_ring(&lane->changed, &lane->lock);
        Job *job = lane->first;
        lane->first = job->next;
        if (!lane->first) lane->last = &lane->first;
        lock_off(&lane->lock);
        int kind = job->work.kind;
        run_work(lane, &job->work);
        if (lane->dead) return;
        lane_free_cells(job->work.cells, job->work.count);
        lock_on(&lane->lock);
        lane->finished = job->serial;
        lane->queued -= job->work.bytes;
        lane->jobs--;
        lane->ticks++;
        ring(&lane->changed);
        lock_off(&lane->lock);
        free(job);
        if (kind == RUN_CLOSE) return;
    }
}

#if defined(__APPLE__)
static int is_allowed(char *message, size_t capacity) {
    const char *wish = getenv("BLOODFRAMES_METAL_WEBGPU");
    if (wish && !strcmp(wish, "1")) return 1;
    snprintf(message, capacity, "WebGPU is off on macOS, because a picture can be wrong there without an error. Use WebGL, or render on Windows or Linux. To try it, set BLOODFRAMES_METAL_WEBGPU=1");
    return 0;
}
#else
static int is_allowed(char *message, size_t capacity) { return 1; }
#endif

Lane *lane_open(char *message, size_t capacity) {
    if (!is_allowed(message, capacity)) return NULL;
    lock_on(&library_lock);
    int ok = load_library(message, capacity);
    lock_off(&library_lock);
    if (!ok) return NULL;
    if (dead_lanes >= MOST_DEAD_LANES) {
        snprintf(message, capacity, "WebGPU stopped %d times, so it does not start again", (int)dead_lanes);
        return NULL;
    }
    Lane *lane = calloc(1, sizeof *lane);
    if (!lane) return NULL;
    lane->last = &lane->first;
    lane->events_end = &lane->events;
    if (start_thread(lane)) return lane;
    fail(message, capacity, "a new thread", system_error());
    free(lane);
    return NULL;
}

static void give_up(Lane *lane) { mark_dead(lane, "the GPU did not finish its work in time. A shader can have a loop without an end"); }

static int wait_until(Lane *lane, uint64_t serial, int is_queue_short) {
    uint64_t began = milliseconds(), moved = began;
    int64_t ticks = lane->ticks;
    lock_on(&lane->lock);
    while (!lane->dead && !lane->crashed && (is_queue_short ? lane->queued > MOST_QUEUED || lane->jobs >= MOST_JOBS : lane->finished < serial)) {
        wait_a_moment(&lane->changed, &lane->lock);
        uint64_t now = milliseconds();
        if (lane->ticks != ticks) {
            ticks = lane->ticks;
            moved = now;
        }
        if (now - moved < STUCK_MS && now - began < PATIENCE_MS) continue;
        lock_off(&lane->lock);
        give_up(lane);
        return 0;
    }
    lock_off(&lane->lock);
    return !lane_is_dead(lane);
}

int lane_wait(Lane *lane, uint64_t serial) { return wait_until(lane, serial, 0); }

uint64_t lane_post(Lane *lane, Work work) {
    Job *job = calloc(1, sizeof *job);
    if (!job || !wait_until(lane, 0, 1)) {
        free(job);
        lane_free_cells(work.cells, work.count);
        return 0;
    }
    job->work = work;
    lock_on(&lane->lock);
    job->serial = ++lane->posted;
    *lane->last = job;
    lane->last = &job->next;
    lane->queued += work.bytes;
    lane->jobs++;
    ring(&lane->changed);
    lock_off(&lane->lock);
    return job->serial;
}

void lane_close(Lane *lane) {
    if (!lane) return;
    uint64_t last = lane_post(lane, (Work){.kind = RUN_CLOSE});
    int ok = last && lane_wait(lane, last);
    end_thread(lane, ok);
    for (Event *e = lane_events(lane); e;) {
        Event *after = e->next;
        free(e);
        e = after;
    }
    if (!ok) return;
    free(lane->things);
    free(lane->arena);
    free(lane);
}

void lane_free_cells(Cell *cells, size_t count) {
    for (size_t i = 0; cells && i < count; i++) free(cells[i].blob);
    free(cells);
}
