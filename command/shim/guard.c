#include <stdint.h>
#include <stdio.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum { TOO_MUCH_MEMORY = 4 };
static const uint64_t LEAST_BYTES = 268435456ull, NORMAL_BYTES = 8589934592ull;
static HANDLE job, port;
static uint64_t cap;

static uint64_t normal_cap(void) {
    MEMORYSTATUSEX memory = {sizeof memory};
    if (!GlobalMemoryStatusEx(&memory)) return NORMAL_BYTES;
    uint64_t most = memory.ullTotalPhys / 4 * 3;
    return most < NORMAL_BYTES ? most : NORMAL_BYTES;
}

static DWORD WINAPI watch(LPVOID unused) {
    DWORD message;
    ULONG_PTR key;
    LPOVERLAPPED detail;
    char text[400];
    (void)unused;
    while (GetQueuedCompletionStatus(port, &message, &key, &detail, INFINITE)) {
        if (message != JOB_OBJECT_MSG_NOTIFICATION_LIMIT && message != JOB_OBJECT_MSG_JOB_MEMORY_LIMIT) continue;
        int length = snprintf(text, sizeof text, "\nbloodframes stopped, because it and ffmpeg together used more than %llu MB of memory.\nMake the film smaller, or change the limit with `--memory-limit MB`.\n", (unsigned long long)(cap >> 20));
        DWORD written;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), text, (DWORD)length, &written, NULL);
        TerminateJobObject(job, TOO_MUCH_MEMORY);
    }
    return 0;
}

static int set_limits(void) {
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION hard = {0};
    JOBOBJECT_NOTIFICATION_LIMIT_INFORMATION soft = {0};
    JOBOBJECT_ASSOCIATE_COMPLETION_PORT link = {job, port};
    hard.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_JOB_MEMORY | JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    hard.JobMemoryLimit = (SIZE_T)(cap + cap / 4);
    soft.LimitFlags = JOB_OBJECT_LIMIT_JOB_MEMORY;
    soft.JobMemoryLimit = cap;
    return SetInformationJobObject(job, JobObjectAssociateCompletionPortInformation, &link, sizeof link)
        && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &hard, sizeof hard)
        && SetInformationJobObject(job, JobObjectNotificationLimitInformation, &soft, sizeof soft)
        && AssignProcessToJobObject(job, GetCurrentProcess());
}

int32_t bfguard_start(uint64_t bytes) {
    if (job) return 1;
    cap = bytes ? bytes : normal_cap();
    if (cap < LEAST_BYTES) cap = LEAST_BYTES;
    job = CreateJobObjectW(NULL, NULL);
    port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 1);
    HANDLE thread = job && port ? CreateThread(NULL, 65536, watch, NULL, 0, NULL) : NULL;
    if (!thread) return 0;
    SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
    CloseHandle(thread);
    return set_limits();
}
#else
int32_t bfguard_start(uint64_t bytes) {
    (void)bytes;
    return 1;
}
#endif
